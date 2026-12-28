# Project history

This project was built as a sequence of numbered specs: roadmap items `R01`...`R11a` and standalone items
`A01`...`A12`. Each spec states a goal, records numbered decisions (`D1`, `D2`, ...) and splits the work into numbered
tasks (`T01`, `T02`, ...). Comments and notes in the source refer to them, for example "spec R09c D38" means decision
38 of spec R09c, "(D41 of spec R09c)" is the same form, and "spec R10a T04" means task 4 of spec R10a. This file
summarizes each spec and lists every decision, so those references can be looked up. The full specs are written in
Portuguese and are kept in the authors' research repository, not in this one. Decision numbers continue across a split
spec (R08b starts at D19 and R08c at D35, both continuing R08a), and a few specs list their decisions slightly out of
order.

## Milestones

- **R01** (2026-11-29): source files renamed to `segNNN_slug.c`.
- **R02** (2026-11-29): headless regression net (`tools/headless_check.py`) replaces the per-function difftest as the
  safety net.
- **R03** (2026-12-01): game code no longer calls Win32 directly outside networking; a SDL3 platform layer takes over.
- **R03b** (2026-12-05): networking reduced to TCP/IP behind `plat_net.h`; the game's import table leaves the SDL exe.
- **R04** (2026-12-05): the THRASH video driver is built into the exe.
- **A01, A02** (2026-12-05 onward): stream race in the headless runtime fixed; an AI autopilot drives the player's car
  in scripts.
- **R05** (2026-12-06): the SDL build becomes the default build, with a played checklist and a LAN test against the
  original.
- **R06** (2026-12-07): all assembly removed from the build, converted to C and checked bit by bit.
- **A03, A04** (2026-12-07 to 12-08): `build/` folders and tools cleaned up; the SDL build gets its own config file.
- **R07** (2026-12-11): only the SDL build remains (Win32 build, injected DLL and difftest removed; tag
  `compat-original`).
- **R08a, R08b, R08c** (2026-12-11 to 12-12): the game moves from Open Watcom to Clang i686 with CMake, GCC as a
  cross-check (tag `ow-final`).
- **R09a, R09b, R09c** (2026-12-12 to 12-14): 64-bit pointers; the x86-64 SSE build becomes the product (tag
  `i686-final`).
- **R10a, R10b** (2026-12-14 to 12-15): the game compiles, passes the net and runs visibly on Linux x86-64.
- **A05, A06** (2026-12-15): the data block moves to `.bss`; the system libc replaces most of the game's own libc.
- **R11a** (2026-12-17): ARM64 build on Linux, run under QEMU, passes the same net.
- **A07** (2026-12-16): the product no longer uses x87 assembly.
- **A09, A10** (2026-12-18 to 12-19): focused scripts for untested screens; a `void`-return defect found by them is
  fixed.
- **A12** (2026-12-20): `src/` reorganized into per-area folders.
- **R11b** (macOS) is planned and has no spec yet.

## R01: Readable source file names

Goal: the 955 per-segment source files were named only `segNNN.c`/`.asm`, so finding the sound, network or physics
code needed a lookup table. The files were renamed to `segNNN_slug.c` driven by `segnames.tsv`, with no change to the
executable. Tools were taught to resolve a segment by its number.

Decisions:
- **D1**: File names use the format `segNNN_slug.c`, with the number first.
- **D2**: The `segnames.tsv` table is adopted as it was, without a new review.
- **D3**: `segnames.py apply` performs the renames with `git mv` and `check` reports files missing from the table.
- **D4**: Only instructions and tools are updated; in technical notes and history, `segNNN.c` still refers to a file
  by its number.
- **D5**: After the rename, `propose` only adds new segments and does not change existing rows; `--refresh`
  regenerates the non-manual ones.
- **D6**: Name resolution is shared Python code in `tools/segnames.py`, plus a small glob function in shell scripts.
- **D7**: Tools accept both names (with and without slug) before the rename, so the rename commit contains only renames.
- **D8**: Test names stay `test_segNNN`, independent of the slug.
- **D9**: `orig_entries.asm` and the support files of the old `src/test` stay as they are.
- **D10**: Comments in code that mention another segment by number are left alone.

## R02: Headless regression net

Goal: replace the difftest (a per-function comparison with the original) with a guarantee that keeps working once the
code changes on purpose (R06 onward). A deterministic headless battery runs the main game modes, records menus, cars,
drawing, sound and written files as a trace, and compares it with references taken from code the difftest had proven
equal to the original. One command reports the first divergence per channel.

Decisions:
- **D1**: A headless SDL build runs the same scripts against the same references as the normal headless build.
- **D2**: New trace channels cover all cars, a drawing hash, a sound hash and the intro videos.
- **D3**: Full races were to be covered by recording key presses per simulation tick from the visible game (reversed
  by D15).
- **D4**: New modes: career and save/load, options, split screen, intro videos and replay.
- **D5**: The trace has prefixed channels (`M` menu, `C` cars, `R` drawing, `A` sound, `F` files) in one file, and
  `headless_check` reports the first divergence of each channel.
- **D6**: Drawing and sound are hashed per window of 32 ticks (0.25 s); `--fine` records one hash per frame/block for
  investigation.
- **D7**: Sound in headless is a null driver inside the exe, driven by the virtual clock (ticks and `mixer_render`
  every 10 virtual ms on the main thread).
- **D8**: Sound-driver swaps and new waits enter game code only under `#ifdef NFS4_HEADLESS`.
- **D9**: The files channel hashes (md5) the `SaveData` files that changed relative to a snapshot at the end of a run.
- **D10**: Per-script options live in a header line (`#! ini ...`, `#! timeout ...`) read by `headless_check`.
- **D11**: LAN networking is outside the battery.
- **D12**: Existing references are regenerated in the new format, accepted only if channel `M` plus `g_cars[0]`
  reproduce the old references line by line.
- **D13**: Comparison is exact by default; tolerance is allowed only for a channel measured to be unstable, with the
  measurement recorded.
- **D14**: Channels can be switched on and off in the exe (`NFS4H_CHANNELS`), in `headless_run.py`, in
  `headless_check.py` (`--channels`/`--skip`) and per script (`#! channels`).
- **D15**: Full-race and post-race replay are left out of the battery because deterministic replay of a recorded race
  diverges (keys are stamped at window arrival, not at the consuming tick); replay stays covered by `loadsave.txt`
  (reverses D3).

## R03: Platform layer on SDL3

Goal: remove all non-network Win32 calls from the game code so the game can leave Windows. The SDL build now calls
only a platform layer (`src/sdl/`) that uses SDL3 and, in a closed list of cases, the OS behind `#ifdef _WIN32`. A
static audit tool and a runtime probe measure the result. Networking and the import table were split into R03b.

Decisions:
- **D1**: R03 is split into this spec (system) and R03b (winsock, IPX, serial, modem/TAPI, RAS, NPS, Roger Wilco and
  the linker-generated `.idata`).
- **D2**: Win32 is replaced inside the game's own platform wrappers under `#ifdef NFS4_SDL`; scattered direct callers
  are redirected to those wrappers or to the platform layer.
- **D3**: Files and directories go through SDL3 (`SDL_IOStream`, `SDL_GlobDirectory`, `SDL_GetPathInfo`); file mapping
  becomes a read into memory and free disk space returns a fixed large value.
- **D4**: The SEH in seg042 stays, isolated in one platform function in `src/sdl/sdl_win32.c`.
- **D5**: The audio CD (MCI and the winmm mixer) is cut from the SDL build; the CD answers "no disc".
- **D6**: Principle: game code does not call the OS; the platform layer uses SDL3 and falls back to the OS only behind
  `#ifdef _WIN32`, in a closed list.
- **D7**: Generic facilities (critical sections, `Sleep`, `GetTickCount`, threads, events) are ported in all segments,
  including network ones.
- **D8**: Win32 code that the probe shows never runs in the SDL build is stubbed out under `NFS4_SDL` instead of being
  ported.
- **D9**: `[SDL] Clock=0` (original winmm timer and clock) is removed from the SDL build; `TickLog` stays.
- **D10**: Outside networking, registry use is dropped: CD autoplay is cut and the Desktop folder comes from
  `SDL_GetUserFolder`.
- **D11**: A custom INI implementation (`src/sdl/sdl_ini.c`) reproduces `GetPrivateProfile*` semantics on the same
  files, checked by a differential test against Windows.
- **D12**: The normal build does not change: everything is under `NFS4_SDL`.
- **D13**: Headless SDL keeps using the same references; runtime hooks that depended on the IAT move to platform hook
  points.
- **D14**: `thread_terminate` in the SDL build exits cooperatively when the thread leaves its loop, otherwise the
  thread is detached until the process ends.
- **D15**: In this spec the `.idata` stays copied; "done" is measured by the static audit and the runtime probe, not
  by the import table.

## R03b: Networking and the import table

Goal: close the second SDL layer. After R03 the SDL exe still carried the original's whole import table (224 imports
of 10 DLLs). Networking was reduced to TCP/IP behind a platform socket interface, other transports were turned into
"unavailable", and the game's import table was removed from the SDL exe.

Decisions:
- **D1**: The SDL build keeps only TCP/IP; IPX, serial, modem (AT and TAPI), RAS dial-up, RaceNet/NPS and Roger Wilco
  become "unavailable" in SDL.
- **D2**: Testing is a manual LAN session against the original `nfs4.exe` (SDL as host and client) plus an automatic
  loopback differential test of the interface.
- **D3**: The socket interface (`plat_net.h`, `sdln_*` functions) keeps the winsock 1.1 shape (integer `SOCKET`,
  winsock `fd_set`, `WSAE*` codes), so game code is unchanged and only the `ws_*`/`IAT_` macros change.
- **D4**: On Windows the implementation calls `wsock32`, not `ws2_32`.
- **D5**: Only the Windows implementation is done here; POSIX is left to a later spec.
- **D6**: Unavailable transports are cut at the edge: functions that touch the OS (IPX provider registration, modem
  enumeration, COM, RAS, NPS DLLs, Roger Wilco, autodial) return the "none" path the original already handles.
- **D7**: The "serial" button is disabled in SDL (`netmenu_connection_screen_init`), as the game already does for modem.
- **D8**: `SM_NETWORK` becomes a platform function that reports a network as present.
- **D9**: Loading the THRASH driver (seg316, seg134, seg380) uses
  `SDL_LoadObject`/`SDL_LoadFunction`/`SDL_UnloadObject` in SDL.
- **D10**: The game's import table leaves the SDL exe (`--no-game-imports` in `mkstatic3.py`), while its bytes stay as
  data in `nfs4_data_org`.
- **D11**: As a trap, `main` first replaces every slot of the game's table with a thunk that logs `DLL!name` and
  exits; code that needs a slot rewrites it deliberately afterwards.
- **D12**: The TAPI stubs in seg642 (assembly) stay in the build, unreachable in SDL, and move from audit category
  `R03b` to `R06`.
- **D13**: The audit gains an import-directory check (`--imports`): no game descriptors, and each linker import used
  only by owners in allowed categories.
- **D14**: The intermittent `stream_get` crash seen in final verification does not block R03b and is tracked as A01.

## R04: Video driver inside the exe

Goal: compile the SDL3 THRASH video driver into the exe so the game folder needs only the exe and `SDL3.dll` besides
data. The built-in driver behaves like the DLL, and earlier open items (videos, lens flare, screenshot, windowed mode)
were verified by observation.

Decisions:
- **D1**: The visible SDL build always uses the built-in driver and ignores `[NFS4] ThrashDriver`; an external DLL is
  used only with `[SDL] ThrashDll=<name>`.
- **D2**: One source, two builds: the same driver source compiles into the exe and still builds the MSVC DLL.
- **D3**: Scope: the built-in driver with the same behavior as the DLL, plus observation and fixing of the layer-1
  leftovers (videos, lens flare, screenshot, windowed mode).
- **D4**: Driver options live in `[SDL]` of `nfs4.ini` (`VSync`, `Scale`, `Render`, `MSAA`, `FXAA`, `Dump`,
  `DumpEvery`); `SDL3THRASH_*` environment variables still win.
- **D5**: Driver logging goes to the platform log (`nfs4_sdl.log`, prefix `video:`) under `[SDL] Log`;
  `SDL3THRASH_LOG` still gives a separate file.
- **D6**: In headless SDL the driver is still chosen by `[NFS4] ThrashDriver` (the runtime forces `null`); the special
  name `builtin` selects the built-in driver with a hidden OpenGL window.
- **D7**: Measuring or improving performance and the 2-tick MSAA delay in headless is out of scope.
- **D8**: The built-in driver drops `DllMain`, loading `SDL3.dll`, `CoInitializeEx` and affinity handling, and uses
  only `SDL_*` functions; the DLL keeps its Win32 code under `#ifndef THRASH_BUILTIN`.
- **D9**: The game finds the driver's 33 functions through a name-to-address table in the driver itself; seg316 still
  calls `THR_LOAD`/`THR_PROC`/`THR_FREE`, now through the platform.
- **D10**: The built-in driver does not read `thrash.ini`: render flags, fog and the driver path are fixed values, and
  the prior driver-load step is skipped.

## R05: SDL becomes the default build

Goal: a milestone that makes the SDL build the project's build: daily commands produce and test it, it is installed
next to the original and played against a checklist covering all modes, options, save/load and videos, and a LAN
session against the original. Modes without headless scripts got new ones, and controller rumble was implemented for
the SDL build.

Decisions:
- **D1**: Defaults are inverted: `bash tools/build_static3.sh` builds SDL and the Win32 build needs `WIN32=1`.
- **D2**: `SDL=1` is still accepted, `WIN32=1` together with `SDL=1` is an error, and `POISON=1` implies `WIN32=1`.
- **D3**: The Win32 build remains a criterion (byte-identical to `master`) as far as possible; later specs decide when
  to drop it (done in R07).
- **D4**: `headless_run.py --build` defaults to `sdl`, and `headless_check.py` runs both builds, SDL first.
- **D5**: `tools/install_sdl.py` installs the SDL build in the game folder as `nfs4_sdl.exe` plus `SDL3.dll` next to
  the original, with `--remove`, without touching `nfs4.exe`.
- **D6**: Before the first install and each checklist session, `install_sdl.py` backs up the user's `SaveData`.
- **D7**: `hang_watch.py` also looks for `nfs4_sdl.exe`.
- **D8**: Defects found by the checklist are fixed inside R05, each with a headless script reproducing it where
  possible.
- **D9**: LAN test: the SDL build on one PC against the original `nfs4.exe` on another, one race as host and one as
  client.
- **D10**: New scripts for uncovered modes are written by hand with `waitmenu`/`select`, use the autopilot (`autodrive
  2`) in races, and enter `headless_check.py` with their own references.
- **D11**: Controller rumble in the SDL build converts active DirectInput-style effect magnitudes to
  `SDL_RumbleGamepad`, with `[SDL] Rumble`, `RumbleGain` and `RumbleLog`.
- **D12**: The checklist is its own file, `checklist.md`, one item per line with result and notes columns; the
  original is opened only when something looks different.
- **D13**: Races run to the finish only where the end changes state: tournament and knockout, career, High Stakes and
  Hot Pursuit as the racer; other modes use short scripts.
- **D14**: Hot Pursuit as police and split screen use a short script without the autopilot; extending the autopilot to
  them is deferred.

## R06: End of assembly

Goal: the exe was built entirely from source, but part of it was the original's assembly (25 `segNNN_*.asm` files plus
`orig_entries.asm`, tied to 32-bit x86 and private register conventions). R06 converted it to clean C with normal
signatures while the difftest still applied, so each new function was compared bit by bit with the original. At the
end the build assembles no `.asm` and has no `naked` shims.

Decisions:
- **D1**: MMX and IDCT kernels become scalar C, without intrinsics.
- **D2**: Each function becomes C with a normal signature and static callers call it directly; the original convention
  survives only in a `naked` shim compiled outside `NFS4_STATIC` (superseded by R07 D1, which removed the DLL).
- **D3**: Dead code leaves the build when proven dead; pointers left in data tables become a trap (`re_dead_code`)
  that logs the address and calls `fatal_error`.
- **D4**: Conversion must be bit-exact, floats included: difftest with 0 divergences and the headless net without
  `--update` throughout R06; a float function that does not close stops the work for a case-by-case question.
- **D5**: Scope is the `.asm` files and the 13 `naked` shims; `#pragma aux` with instructions (FPU, `cpuid`, `bswap`,
  `fpatan`, `emms`, x87 copies, `div`) are left to a later spec.
- **D6**: Code that is reachable but not exercised in headless is converted, not removed, and goes to manual testing.
- **D7**: `orig_entries` fragments become C functions with their own signatures or are absorbed into the C function
  that uses them.
- **D8**: Import stubs (`jmp [iat]`) become direct calls of the declared API or of the platform; TAPI stubs become C
  with late binding through `GetProcAddress`, Win32 only.
- **D9**: The Win32 static exe changes on purpose with each task; the per-task guarantee is difftest 0 divergences,
  unchanged headless net, and DLL and builds OK.
- **D10**: `asm_gen.py` leaves the build but stays as a disassembly consultation tool; `static_asm.py`,
  `static_asm_cmp.py`, `static3c_entries.py` and `entries.tsv` become historical.
- **D11**: Order goes from simple to risky: tools and proof first, then import/TAPI/runtime, graphics, and sound last.
- **D12**: (T08, case of D4) Mono XA ADPCM (seg370) stays in C even though it is not bit-exact in every case: it is
  exact for filters 0-3 (the only XA ones) and whenever the original output is finite, while filters 4-15, which read
  garbage neighbouring coefficients (down to about -2.3e38), can differ in inf/NaN output because the original keeps
  history in extended-exponent x87 registers and the C in double; the test compares both cases.
- **D13**: The MMX arithmetic helper header moves from T08 to T09, since the mixer kernels are its first users.
- **D14**: (T09, case of D4) The `mixu8m_mix`/`mixu8s_mix` kernels take the low byte of each sample from MMX registers
  (MM6, or MM4/MM5) left by earlier code; the C models them starting at 0, so it is bit-exact when they enter zeroed
  and otherwise differs by garbage x volume >> 16, at most 128 on a 16-bit sample (about -48 dB); the test is
  bit-exact with zeroed registers and bounded by 128 with random garbage, and these kernels only run with 8-bit
  samples, which the game does not use; in T10 the same rule applies to `resamp_lerp_s8_*` (seg545), with bound 2.

## R07: SDL build only

Goal: the final target became a multiplatform source (Windows, Linux, Mac) that behaves like the original with the
same assets. The compile-compatibility link with `nfs4.exe` (Win32 build, injected DLL, difftest, register shims) tied
the code to Open Watcom and x86 and doubled the cost of every change. R07 left a single build, the SDL one, still with
Open Watcom and an identical exe. The previous point is the tag `compat-original`.

Decisions:
- **D1**: Only the SDL build (normal and headless) continues; the Win32 build, Win32 headless, POISON, incremental
  DLL, difftest and `sdl3thra.dll` driver are removed.
- **D2**: The built-in driver source becomes `src/sdl/sdl_video.c` without the DLL side; `src/sdl3thrash/` is removed.
- **D3**: Cleanup is limited to what is only for Win32 and the DLL; the address markers (`RE_HOOK`, `RE_STATIC`,
  `RE_FN`, `DREF`/`DATAR`, `RE_IAT`) stay for now (removed by R08a D3 and D6).
- **D4**: `src/test/` and `tools/difftest.sh` are deleted, recoverable through the tag.
- **D5**: `--record` and `--watch` move to headless SDL as a runtime visible mode (`NFS4H_MODE=record/watch`) with a
  visible window, real keyboard and the built-in driver.
- **D6**: In record and watch modes the sound is the headless null sound and controllers are off.
- **D7**: The null THRASH driver stays a DLL (`build_null_driver.sh`); superseded by R10a D17.
- **D8**: The criterion of each change becomes the SHA-1 of `build/sdl/nfs4_static.exe` equal to `master` (unless on
  purpose) and `headless_check.py` OK; Win32 and difftest criteria leave the docs.
- **D9**: The roadmap is renumbered: R08 modern compiler, R09 Linux 32-bit, R10 64-bit, R11 Mac ARM64 (the order was
  changed later: 64-bit became R09 and Linux R10).
- **D10**: `#if` collapsing is done by a script (`tools/unifdef.py`), not by hand.
- **D11**: Win32-only segments that are dead in SDL (DirectInput, IPX, modem, TAPI, RAS...) stay in the build.
- **D12**: In T05 the exes may change only through the reordering of `autodrive.c` statics, with identical
  disassembly; the T05 hashes become the reference.

## R08a: Preparing the code (still on Open Watcom)

Goal: the game was built only with Open Watcom. R08 as a whole moves it to Clang i686 with CMake, with GCC i686 as a
cross-check; R08a prepares the code while still on Open Watcom: toolchain, the `cc.h` compiler layer, the game's own
libc, plain-C references and no SEH. R08 was split into R08a, R08b and R08c.

Decisions:
- **D1**: Open Watcom and Clang coexist until Clang passes the net (R08b); R08c removes Open Watcom and the tag
  `ow-final` marks its last commit.
- **D2**: Clang must produce traces identical to Open Watcom's without `--update`; a divergence proven to be only
  compiler float rounding may become a new reference, with the proof recorded.
- **D3**: `RE_HOOK(0xaddr)`/`RE_STATIC(0xaddr)` become a `/* 0xaddr */` comment, and `nfs4_data.c` stops being
  generated and becomes a hand-edited source.
- **D4**: GCC i686 is a cross-check in R08c: it compiles warning-free for the chosen set and runs the net; divergences
  are recorded and do not block.
- **D5**: Per-area folders are deferred (later done as A12).
- **D6**: `DREF(x)` becomes `(uintptr_t)&x`, `DATAR(t, r)` becomes `(*(t *)(r))`, `DREF_VA(r)` becomes `(r)` and
  `RE_FN`/`RE_FNC` becomes `(uintptr_t)name`, all by script, and `re.h` loses these macros.
- **D7**: A portable toolchain lives in `ext/` (outside git): llvm-mingw, CMake, Ninja, GCC i686 and SDL3 for mingw,
  with the environment set by `tools/toolenv.sh`.
- **D8**: A compiler layer, `src/include/cc.h`, holds the needed inline asm (x87, `cpuid`, `bswap`, atomics) with a
  `__WATCOMC__` branch and a GNU branch; math functions the OW inlined become explicit x87 in the GNU branch (the OW
  branch left in R08c).
- **D9**: The game's libc becomes a layer in our own C (`nfs4_libc.c`), forwarding to the system libc what does not
  change behavior and implementing what does (`rand`/`srand` with the OW LCG, `qsort` with the game's algorithm,
  `vsprintf` and others) (later reduced by A06).
- **D10**: Planned Clang game flags: `-m32 -march=i686 -mfpmath=387 -O2 -funsigned-char -fshort-enums -fwrapv
  -fno-strict-aliasing -fno-delete-null-pointer-checks -ffp-contract=off`, ABI-related warnings as errors (the game's
  `-O2` was replaced by `-O0` in R08b D33).
- **D11**: Output folders during coexistence are `build/clang-sdl`, `build/clang-headless-sdl` and `build/gcc-*`; in
  R08c Clang takes `build/sdl` and `build/headless-sdl`, with `bash tools/build.sh` as a CMake wrapper.
- **D12**: The Clang exe must be reproducible: two clean builds give the same SHA-1.
- **D13**: Compiler SEH is removed: the crash guard and debugger probe use a vectored handler with `setjmp`/`longjmp`,
  and the two `naked` platform functions get a GNU branch.
- **D14**: `ext/openwatcom` stays on disk after R08c only for consultation tools (`wdis` in `disasm_orig.py` and
  `asm_gen.py`).
- **D15**: R08 is split into R08a, R08b and R08c, each with its own spec, branch and review; each task fits one
  session and bulk work is scripted.
- **D16**: Cheaper subagents may do wide sweeps and triage of net divergences, returning only conclusions; cause
  analysis, code changes and commits stay in the main session.
- **D17**: In T04, disassembly may change where an `RE_FN` call became a direct call, provided function-by-function
  proof shows it is only that and the net passes without `--update`.
- **D18**: Without markers, `gen_data.py check` derives each code pointer's function from `names.tsv` and the link
  map; targets outside it (R06 code fragments) only need to land at the start of a mapped function.

## R08b: Clang build with CMake

Goal: make the same game build with Clang i686 (llvm-mingw) and CMake, with Open Watcom still alive, and prove it is
the same game: the headless net gives 18 of 18 against references made by Open Watcom. This spec inherits D1-D16 of
R08a and numbers its own decisions from D19 (D17 and D18 belong to R08a).

Decisions:
- **D19**: The whole data block goes into the Clang exe, including the original's 4.3 MB of `.bss` zeros (about 6.7 MB
  instead of 2.4 MB), to be revisited (superseded by A05).
- **D20**: A divergence caused by the libc (UCRT versus the OW libc) is fixed in `nfs4_libc.c` with the OW result and
  never by `--update`; using a standard libc was left for later study (done in A06).
- **D21**: `CLANG=1 bash tools/build.sh` runs the generators and then CMake with Ninja into `build/clang-sdl` or
  `build/clang-headless-sdl`; plain `build.sh` stays Open Watcom until R08c.
- **D22**: The Clang link matches Open Watcom's where it matters: fixed base 0x400000, no relocations, no NX, GUI
  subsystem, 1 MB/64 KB stack and heap, no `--gc-sections`, no timestamp, no debug info, and an lld map in
  `linked.map`.
- **D23**: Warnings use the default set with ABI-related ones as errors
  (`-Werror=implicit-function-declaration,int-conversion,incompatible-pointer-types,return-type,implicit-int`), with a
  few `-Wno-*` for original code in `src/game`; the build is warning-free.
- **D24**: The whole Clang build uses a 32-bit `time_t` (`-D_USE_32BIT_TIME_T`).
- **D25**: Watcom extensions missing in Clang (`bcopy`, `_nmalloc`, `_nfree`, `stackavail`, `setenv`,
  `_dos_getdiskfree`) are always declared in the generated `nfs4_libc.h`, and the headless `_bprintf`/`_vbprintf`
  become our own function with Watcom's return value.
- **D26**: The data block is aligned to 256 with `__attribute__((aligned(256)))` under `__GNUC__` in `nfs4_data.c`.
- **D27**: Resources use `llvm-windres` (`src/res/nfs4.rc`), SDL3 comes from the mingw package and winsock links with
  `-lwsock32`.
- **D28**: A single map reader, `pe_image.read_map`, understands both the `wlink` and lld formats, and the other tools
  drop their own copies.
- **D29**: The net selects its build with `headless_check.py --build clang`; the references stay the Open Watcom ones,
  and `--update` is allowed only with the float proof of R08a D2, never for libc.
- **D30**: The null driver (`nullthra.dll`) is also built by CMake with Clang.
- **D31**: Net divergences become tasks T07a, T07b..., one per cause, each with a commit and resume state; a game-code
  fix must not change the Open Watcom exe unless on purpose.
- **D32**: The D25 declarations stay under `#ifndef __WATCOMC__` in `nfs4_libc.h` until R08c, because seen by Open
  Watcom they would reorder `autodrive.c` statics and change that exe.
- **D33**: Game code (`src/game` and `autodrive.c`) compiles with `-O0` in Clang (the semantics of OW `-op`: every
  assignment is stored and every read reloaded, where LLVM `-O2` keeps 80-bit floats in registers); platform, libc and
  runtime stay `-O2` (the game returns to `-O2` in R09c D41).
- **D34**: In headless, with no mouse device, three callers of `dinput_poll_mouse` initialize their locals as an idle
  mouse, only under `NFS4_HEADLESS`; the headless Open Watcom exe changes and the channel R references are updated
  with `--update`.

## R08c: GCC cross-check and Open Watcom exit

Goal: finish R08. GCC i686 becomes a cross-check compiler; Open Watcom leaves the build, so Clang takes `build/sdl`
and `build/headless-sdl`, `__WATCOMC__` branches go, tests stop compiling with Open Watcom and notes use the Clang
exe's SHA-1 as criterion. The game then builds from a toolchain that also exists on Linux and macOS. Numbering
continues from D35.

Decisions:
- **D35**: GCC goes up to a full build (normal and headless) with the same flags as Clang (game at `-O0`), with the
  net run and recorded, plus a separate recorded measurement of the game at `-O2 -fexcess-precision=standard`.
- **D36**: GCC net divergences are recorded (first tick, channel, suspect function) and do not block; a code fix is
  accepted only for a real defect of ours with the Clang exe unchanged or with a documented net pass.
- **D37**: GCC links with the llvm-mingw `lld` (`-fuse-ld=lld`) and the same link options as Clang, with
  `-static-libgcc`, falling back to WinLibs `ld` if needed.
- **D38**: `GCC=1 bash tools/build.sh` builds `build/gcc-sdl` and `build/gcc-headless-sdl` (`cmake/gcc-i686.cmake`),
  and `headless_check.py`, `headless_run.py` and `install_sdl.py` gain `--build gcc`.
- **D39**: Tests that compare with Open Watcom receive its output frozen in git (small outputs whole, the `libc_cmp`
  output as a SHA-1 per result block); a full diff uses the `ow-final` tag.
- **D40**: `gen_re.py` stops reading Open Watcom headers; the names they declared are frozen in
  `notes/nfs4/static/libc_names.txt`, and the generated-header test moves to Clang.
- **D41**: The tag `ow-final` marks the last branch commit where the Open Watcom build still works, after GCC and the
  frozen references.
- **D42**: After R08c the SHA-1 criterion is the Clang exe in `build/sdl` and `build/headless-sdl`; the Clang exes do
  not change during R08c except as recorded (see D49).
- **D43**: The net references in `tests/headless/` stay as they are, since Clang already reproduces them; a future
  `--update` comes from Clang.
- **D44**: The manual test includes a LAN session of the Clang exe against the original, host and client, with chat
  and a race.
- **D45**: The data-block zeros in the exe are deferred to R09 (later resolved in A05).
- **D46**: `ext/openwatcom` and `tools/owenv.sh` remain only for queries about the original; no build or test script
  opens them.
- **D47**: In `build.sh`, `CLANG=1` is still accepted and does nothing; `--build ow` is removed from the tools, and
  `objcmp.py`, `mkstatic.py`, `fixobj`, `fixres` and the `wlink` map reader are removed.
- **D48**: Unit tests build through CMake (`NFS4_UNIT_TESTS`, output in `build/unit/<test>`) with flags taken from one
  place; the `tools/test_*.sh` scripts remain entry points, and `test_cc.sh` also runs with GCC.
- **D49**: The import probe (`NFS4SDL_IMPORTLOG=1`) crashed in the Clang exe because lld places the IAT in read-only
  `.rdata`; the fix (`VirtualProtect` on each slot in `sdl_win32.c`) enters in review and changes the exe on purpose
  (exception to D42).

## R09a: Pointer cleanup for 64 bits (still i686)

Goal: Linux and macOS need 64-bit, and macOS has no memory below 4 GB in a 64-bit process, so pointers must really be
8 bytes. The recompiled code stored pointers in `int` and read structs by the i686 layout. R09 was split into three
items; R09a cleans the code in i686 so that it also compiles in x86-64 without any pointer-integer conversion, keeping
the net exact for as long as possible.

Decisions:
- **D1**: Pointers are real 8-byte pointers with a free layout; there is no 4 GB arena and no memory below 4 GB.
- **D2**: R09 is split into R09a, R09b and R09c: first clean the code in i686, then turn x86-64 on.
- **D3**: On x86-64 floats use SSE; x86-64 gets its own references, accepted after checking by behavior and a played
  test.
- **D4**: The target is Windows x86-64 (llvm-mingw and SDL3 x86-64); i686 leaves at the end of R09 (R09c), with a tag.
- **D5**: A LAN session of the x86-64 exe against the original, in both roles, is a criterion of R09 (manual test in
  R09c).
- **D6**: The criterion of R09a is the i686 net 18 of 18 without `--update`, plus the x86-64 probe with no
  pointer-integer conversion; the i686 exe may change.
- **D7**: `int` parameters and variables that hold pointers become pointers: `char *` where access is by raw offset,
  the struct pointer where access is already by field.
- **D8**: A pointer stored in fixed-layout memory is read and written through the pointer type and listed in
  `notes/nfs4/ptr64/slots.tsv`, which R09b uses to fix the layout.
- **D9**: A changed signature goes into `names.tsv` through `notes/nfs4/recomp/sigfix/segNNN.tsv` plus
  `merge_sigfix.py`.
- **D10**: Batches (T05-T08) are done by parallel agents, one file group each, with a shared script
  (`tools/agent_prompts/ptr64.md`); the results are reviewed by sampling and verified before commit.
- **D11**: A permanent probe, `tools/x64_check.sh`, compiles all sources for x86-64 and counts pointer-integer
  warnings per file against a baseline (`x64_warnings.tsv`) as a ratchet, aiming at zero with `-Werror` in those
  categories.
- **D12**: The data block remains a single object (`nfs4_data_org`), not split into variables; in R09a it only starts
  to compile in x86-64.
- **D13**: `cc.h` gains an x86-64 branch (x87 helpers, `cpuid`, `bswap`); i386-only helpers (SEH chain via `FS:[0]`,
  `pushfl`, 64/32 `div`) are declared without definition.
- **D14**: At the boundary with not-yet-retyped code, pointers pass through counted marks (`R09_INT(p)`, `R09_PTR(T,
  i)` in `re.h`) that must all be gone by the end of R09a.

## R09b: The x86-64 exe runs

Goal: deliver an x86-64 exe that runs, with the headless x86-64 passing the net exactly against the i686 references
and the visible exe (SSE) opening. The chosen design keeps i686 numbers in the code: every offset stays the i686 one,
and on x86-64 pointers of each object live in a separate generated block instead of inline. The plan was revised in
the middle (D28) after the first design failed on nested structs.

Decisions:
- **D15**: On x86-64 every object with pointers keeps the full i686 layout with a 4-byte marker in place of each
  pointer, and the real pointers live in an appendix; raw slot accesses go through `PSLOT(Type, p, off)` (revised by
  D28).
- **D16**: The appendix is generated from `notes/nfs4/types/*.tsv`, including minimal structs for untyped objects in a
  new `ptr64.tsv`; `merge_types.py header` emits `uint32_t _p32_<field>` markers (revised by D28 for embedded types).
- **D17**: File buffers that receive pointers use a side table: the buffer stays equal to the file and the 8-byte
  pointers go to a vector allocated alongside, found through the slot macro.
- **D18**: Verification uses an x87 build: the headless x86-64 compiles with `-mno-sse` (with an SSE shim for float
  calls to outside code) and must give 18 of 18 exact against the i686 references without `--update`.
- **D19**: Scope: the headless x86-64 (x87) passes the net, and the visible x86-64 (SSE) compiles and opens with a
  short test; played testing, LAN, SSE references, x86-64 GCC and the i686 exit go to R09c.
- **D20**: The i686 exe stays byte-identical to `master` in every task (normal and headless) unless a recorded
  purposeful change.
- **D21**: The data block follows D15: each pointer field of `nfs4_data_struct.h` gets a 4-byte marker on x86-64 and
  the pointers go to a generated appendix object, `nfs4_data_ptr` (revised by D31).
- **D22**: `X64=1 bash tools/build.sh` builds `build/x64-sdl` (visible, SSE) and `X64=1 HEADLESS=1` builds
  `build/x64-headless-sdl` (x87), linked at a fixed base above 4 GB without `dynamicbase`, and `headless_check.py`
  gains `--build x64`.
- **D23**: The headless x86-64 reserves all free address space below 4 GB at startup, so a pointer truncated to 32
  bits fails immediately instead of working by chance.
- **D24**: Platform: exception guarding uses `AddVectoredExceptionHandler` plus `setjmp`/`longjmp` on x86-64, the two
  `naked` functions become C, and the import probe and traps are disabled on x86-64.
- **D25**: Slot batches (T06-T08) are done by parallel agents with a shared script (`tools/agent_prompts/ptr64b.md`),
  each delivering proposals for minimal structs that are merged serially.
- **D26**: The 626 `-Wshorten-64-to-32` warnings are reviewed only where the arithmetic involves pointer differences
  or object sizes.
- **D27**: Debugging of the x86-64 exe starts with a measurement: T10 runs the 18 scripts, fixes for a limited time
  (up to five distinct causes or one session) and rates complexity as high if more than half still fail before the
  race, fixes do not unblock scripts, a new recurring class of cause appears, or a trace diverges with no cause
  findable through the net's channels; then work stops and the user picks a strategy (candidates: an i686 vs x86-64
  state differential, finer channels, enabling x86-64 in parts, or accepting R09b with some scripts and passing the
  rest to R09c).
- **D28**: Fixed distance per type: after a stop at T03, each pointer-bearing type `T` has a constant distance `D_T`
  from the start of the object to its pointer block, equal for loose and embedded objects, with `PSIZE(T)` covering
  everything (revises D15 and D16).
- **D29**: Families of views of the same object (for example the 31 `MenuEntry` variants) share one pointer block,
  listed in `notes/nfs4/ptr64/families.tsv`.
- **D30**: The layout key `NFS4_PTR64_LAYOUT` gates the D28 layout; without it macros give the i686 values so builds
  and `x64_check.sh` keep compiling per batch (removed in A07, which left a single layout).
- **D31**: The data block uses a mirror on x86-64: `nfs4_data_ptr` has an 8-byte place for each address at 2x the
  offset (9.6 MB of `.bss`), so any word can be a pointer; pointer-word names read the mirror (integer types become
  `intptr_t`), pointer-bearing objects of the block (`g_cars`, `g_menu_entries`, `RList` buckets) move out as
  `nfs4_obj_<name>`, initial values are set by `nfs4_data_ptr_init()` at the start of `main`, all generated by
  `tools/data_ptr64.py`; extra accesses use `PSLOT_DATA`, `NFS4_BLK`, `DFIELD`/`DPTR` and `DATA_CLEARED`/`DATA_MOVED`,
  and since block-resident objects (helicopters, props, pursuit groups, track sectors) are handled as `Car *` by
  generic code, `PSLOT`/`PSLOTN`/`PFIELD` check at run time where the object lives (`nfs4_pslot`).
- **D32**: Pilot tools: families with members of different sizes (such as `GridNode`, with the block after the
  largest), `PCOPY(T, d, s)` and `PCLEARED(T, p)` for copying and clearing a whole object with its pointers, `PVAR(T)`
  for embedded-type locals (a union on x86-64), and `tools/ptr64_check.py` as each agent's check (i686 object equal to
  `HEAD`, x86-64 with the key error-free, pending places).
- **D33**: `RPoly` and render arena nodes (variable size), option B: the 0x20-byte i686 header stays in place with
  markers, the six pointers (`next`, `verts[4]`, `mat`) sit in the type's block right after it (0x20..0x50), and the
  body shifts by `RP_SHIFT = PSIZE(RPoly) - 0x20` (0 on i686, 0x30 on x86-64), with an i686 record of size n taking
  `RP_SIZE(n)` in the arena (aligned to 32); a side table (shadow arena at a fixed distance) was rejected.
- **D34**: Generic lists use side tables: on x86-64 with the key, the `next` link of each `elist` node (seg411) and
  the five list-header pointers (head, tail, key function, user, critical section) live in two runtime hash tables
  (`nfs4_elink`, `nfs4_elist_side`) keyed by node or list address, reached through `ELINK(n)` and `ELIST_SLOT(l, i)`,
  so nodes and lists keep the i686 bytes everywhere; a natural 8-byte link at +0 (it would overwrite
  `SockPacket.addr`) and a node type per list with `PSLOT` were rejected.
- **D35**: The THRASH `about` record and `lock` are read through the `ThAbout` (0x78; pointers at +0x30, +0x38, +0x40)
  and `ThLock` (0x14; `pixels` at +0) types of `ptr64.tsv` by `PSLOT`, with `int` fields at i686 offsets; on x86-64
  both drivers (the null one since T01, the built-in `sdl_video.c` since T08) keep the i686 body with markers and the
  pointers after it (+0x78 and +0x18).
- **D36**: The side table of file buffers (form of D17): each file-layout buffer in which the game stores pointers
  has, on x86-64 with the key, a vector with an 8-byte place per word, found by the buffer base through
  `PSLOT_BUF(base, address)` (the address itself on i686); it grows in 4096-place pages (a place never moves), starts
  zeroed, is freed with `mem_free` of the base (seg183) and is copied on bank relocation (`BUF_COPY`), covering the
  track blob (`g_track_blob`), engine tables, the sound bank, field 0x8a of the sample header and `Mrc.polys`.
- **D37**: Debugging strategy for x86-64 (T10, chosen after the D27 measurement): first audit, by agents, the ~40
  local C structs in game sources that have pointer fields, replacing every fixed size and raw offset or index access
  with `sizeof` and fields (i686 identical), then fix remaining crashes and divergences cause by cause (lldb on the
  exception, probes when needed); the i686 vs x86-64 state differential is used only if a trace diverges with no cause
  findable through the channels.

## R09c: The x86-64 product

Goal: make x86-64 the product. SSE gets its own references accepted by three proofs, the x87 x86-64 build stays as the
exact net tying the code to the original, GCC x86-64 replaces GCC i686 as the cross-check, `-O2` is measured and
adopted if exact, and i686 leaves with the tag `i686-final`. Linux (R10) and Mac (R11) start from one 64-bit build.
Numbering continues from D38.

Decisions:
- **D38**: Two nets: the x87 x86-64 headless (`-mno-sse`, `-O0`) against the frozen i686-derived references in
  `tests/headless/ref/`, and the SSE headless as the product net with its own references in `tests/headless/ref-sse/`.
- **D39**: After the i686 exit, `bash tools/build.sh` is x86-64 SSE in `build/sdl` (`HEADLESS=1` gives
  `build/headless-sdl`), x87 is `X87=1 HEADLESS=1`, GCC is `GCC=1`, and `headless_check.py` has `--build clang`
  (default), `--build x87` and `--build gcc`.
- **D40**: SSE references are accepted with three proofs: (1) the x87 build gives 18 of 18 exact against `ref/`, so
  the logic is right; (2) GCC x86-64 with SSE gives traces identical to Clang SSE, so the numbers are not a compiler
  artifact, and a difference passes only with its cause found and recorded; (3) the review's played test passes;
  before that, a generation with `--update` comes with a per-script summary (first tick differing from x87, channel,
  race end and placings) recorded in the spec.
- **D41**: `-O2` is measured on Clang SSE (`-O2 -fno-strict-aliasing -fwrapv`) and, if exact on both Clang and GCC,
  becomes the product default; x87 stays at `-O0` (the measurement came out exact, so the product is `-O2`).
- **D42**: Everything i686 is removed: the i686 toolchains (Clang and GCC), the CMake i686 branches, the checks
  against `nfs4.exe` (`gen_data`/`gen_rsrc`, valid only for the i686 layout), the import probe and traps,
  `x64_check.sh` (pointer-integer conversions become `-Werror` in the build itself) and the i686 unit tests; `ptr64.h`
  macros stay with an inert i686 branch, and the tag `i686-final` marks the last branch commit where i686 still
  compiles and passes the net.
- **D43**: GCC x86-64 is WinLibs x86-64 (posix, seh, UCRT), same GCC 16.2.0 version as before, with
  `cmake/gcc-x86_64.cmake`, SSE only.
- **D44**: GCC has no `__try/__except`, so its guard uses a vectored handler and
  `__builtin_setjmp`/`__builtin_longjmp` with the same contract as `seh_guarded`, tested by `test_sdl_exc.sh` on both
  compilers.
- **D45**: The `knockout` script becomes robust against race results; its i686 (and x87) reference changes only there,
  with justification.
- **D46**: The "identical" criterion moves to x86-64: `build/sdl/nfs4_static.exe` (x86-64, SSE) is compared by SHA-1
  between `master` and a change, after confirming that it is reproducible.
- **D47**: The seg422 bug (`thread_create_ex` writes 0x14 bytes into an `int[4]`) is fixed after the i686 exit, when
  no i686 exe needs preserving.
- **D48**: The played test is a reduced list of about 25 items from R05 (`checklist.md`) focused on float and 64-bit
  issues, including LAN against the original in both roles.

## R10a: Linux headless

Goal: take the code to Linux x86-64 and prove that the game computes exactly what it computes on Windows: the headless
net runs on Linux (Clang and GCC) and gives 18 of 18 against the same `tests/headless/ref-sse/` references. The
Windows exe stays the product and does not change without reason. R10 was split into R10a and R10b.

Decisions:
- **D1**: R10 is split into R10a (the Linux exe compiles and runs headless, net 18 of 18 with Clang and GCC) and R10b
  (the visible game and played tests on three Linux machines, plus LAN against the original).
- **D2**: The toolchain is the Ubuntu apt packages in WSL (clang, lld, gcc, cmake, ninja, pkg-config, libsdl3-dev,
  gdb), with the list kept in `HANDOFF.md`.
- **D3**: The Linux build links against the system SDL3 (`libSDL3.so.0`).
- **D4**: Clang makes the Linux product and GCC is the cross-check, as on Windows.
- **D5**: Game data for Linux tests is a copy on the WSL ext4 filesystem made by a tool and read-only for tests, which
  link to it by symbolic links.
- **D6**: The Linux GCC enters in R10a (T09) and the LAN in R10b; the data-block zeros and per-area folders stay
  outside R10 (done later as A05 and A12).
- **D7**: The Linux net criterion is exact equality with the Windows `tests/headless/ref-sse/`, with no Linux-specific
  references; a difference is a bug or libc dependency fixed in the code, never by `--update`.
- **D8**: The x87 verification build stays Windows-only and keeps running when game code changes.
- **D9**: One `build.sh` and one CMake serve both systems, using `cmake/linux-clang.cmake` (or `cmake/linux-gcc.cmake`
  with `GCC=1`) and `build/linux-*` folders; `LINUX=1 bash tools/build.sh` from Git Bash forwards to WSL.
- **D10**: No `long` in layout-bearing types or in the game's interface; it becomes `int`/`unsigned int`, with
  `tools/lp64_check.py` failing the build on a new `long`.
- **D11**: Segments no longer include `windows.h`: they include `src/include/plat_win32.h` with the Win32 types,
  constants and structs the game uses at Win64 sizes (`CRITICAL_SECTION` an opaque 40-byte block,
  `EXCEPTION_RECORD`/`CONTEXT` with only the fields seg042 reads), and the few calls such as `Sleep` go to the
  platform (`sdlt_sleep`: `Sleep` on Windows, `nanosleep`/`sched_yield` on POSIX), on both systems.
- **D12**: The Windows criterion is `build/sdl/nfs4_static.exe` identical to `master` in every task, except where D11
  changes code on purpose, in which case the exact SSE, x87 and GCC nets plus a quick played test apply.
- **D13**: The POSIX platform lives in its own file, `src/sdl/sdl_posix.c` (the pair of `sdl_win32.c`, same
  interface): single instance by `flock` on a lock file (`XDG_RUNTIME_DIR`, else `/tmp`); exception guarding by
  `sigaction` (SIGSEGV, SIGBUS, SIGILL, SIGFPE) with an alternate stack (`sigaltstack`) and a per-thread guard stack
  using `sigsetjmp`/`siglongjmp`, synthesizing the `EXCEPTION_POINTERS` that seg042 reads; it also holds the fault
  log, `disk_free` (`statvfs`), `stack_avail`, `setenv`, `file_resize` (`ftruncate`) and `spawnvp` (`posix_spawnp`).
- **D14**: The POSIX branch of `sdl_net.c` translates winsock shapes (`fd_set`, `errno` to `WSAE*`, socket constants,
  `hostent` layout), with `test_sdl_net.sh` as the contract.
- **D15**: One path translator in the platform (`sdlf_native_path`) swaps `\` for `/`, drops the drive letter and
  resolves case-insensitively when the exact name is missing; it is the identity on Windows.
- **D16**: Outside Windows, the `fopen` in `nfs4_libc.c` without `b` emulates Windows text mode (`\r\n` handling) with
  consistent `ftell`/`fseek`.
- **D17**: The headless null THRASH driver moves inside the exe on both systems, and `nullthra.dll` and its copying
  leave (supersedes R07 D7).
- **D18**: The Linux exe is a non-PIE ELF with a fixed base above 4 GB and reproducible output, and headless reserves
  the free space below 4 GB with `mmap` `PROT_NONE`.
- **D19**: The net tools are portable: `headless_run.py` and `headless_check.py` run in the WSL Python with `--build
  linux` or `--build linux-gcc`, forwarded to WSL from Windows, and thread dumps use `gdb`.
- **D20**: The SysV ABI: T06 audits the 83 calls through incompatible types that GCC reports and the variadic calls,
  fixing in the type, on both systems, anything whose meaning changes.

## R10b: Visible game on Linux

Goal: take the Linux product (`build/linux-sdl/nfs4_static`) to real use: window, OpenGL, sound, keyboard, mouse and
controller on a WSLg session, a VirtualBox Arch VM and a real Arch machine, play-tested on each, plus a LAN session
against the original `nfs4.exe`. After it the decompiled code runs as a game on both systems.

Decisions:
- **D1**: Test machines: WSLg on the main PC, a VirtualBox Arch VM on the same PC and a real Arch machine on another
  PC of the LAN.
- **D2**: The Linux exe goes to Arch in a `.tar.gz` package made in WSL (exe, `linked.map`, start script, Linux debug
  tools and a README with pacman packages); the game folder is copied once separately and Arch builds nothing.
- **D3**: The LAN test is played from the real Arch machine and the VM in bridged mode against the original on
  Windows, in both roles (changed by D16).
- **D4**: If the VM's GL does not reach 3.3 core, it uses llvmpipe (`LIBGL_ALWAYS_SOFTWARE=1`), keeping a single code
  path in `sdl_video.c`.
- **D5**: Both Arch machines are reached by ssh with a key; opening the game on their screen counts as opening the
  visible game and is asked first.
- **D6**: Controllers: an Xbox controller on the real Arch machine and the VM (USB passthrough); WSLg has keyboard and
  mouse only.
- **D7**: The Windows product does not change: all changes go to non-Windows branches and tools, and the Windows exe
  stays identical to `master` in every task unless a shared change passes the exact Windows nets and is explained.
- **D8**: Linux uses the same `tools/debug/hang_watch.py`, which recognizes the system and triggers (a) when the
  process is idle for `--idle` seconds without CPU, (b) when the main thread handles no events for `--hung` seconds,
  through a heartbeat the exe writes to shared memory (`/dev/shm`) on each pass of the event loop, and (c) on the
  Enter key in its terminal, since Wayland has no global hotkey; it dumps through `thread_dump_gdb.py` and kills the
  game, and the Linux product calls `PR_SET_PTRACER_ANY` in `sdl_posix.c`.
- **D9**: On WSLg the game runs through `headless_run.py --sdl --build linux`, and the Arch package installs the exe
  inside a writable copy of the game folder as `nfs4_sdl` plus `nfs4_sdl.sh` with a manifest.
- **D10**: The headless `record` and `watch` modes run on WSLg (`headless_run.py --record`/`--watch --build linux`).
- **D11**: The Linux product is the Clang build (`build/linux-sdl`); Linux GCC stays only in the net and is not
  packaged.
- **D12**: The start script `nfs4_sdl.sh` checks dependencies (`ldd`, `libSDL3` version), runs the game from its
  folder and accepts `--softgl` and `--watch`.
- **D13**: The autopilot does not take over the police car (`Car.flags & 0x20`), because the racer's plan reads a
  police group the player's Hot Pursuit car lacks and the game crashed, also on Windows; `autodrive.c` is in the
  product, so the Windows exe changes on purpose with the Windows nets still exact.
- **D14**: The WSL user is added to the `render` and `video` groups so Mesa can open the render device.
- **D15**: On WSLg the default GL is llvmpipe: `headless_run.py` no longer sets `GALLIUM_DRIVER=d3d12`, because the
  Ubuntu Mesa d3d12 driver hung the game in 4 of about 11 startups (the main thread takes a Mesa mutex twice in
  `glTexSubImage2D`, and `GALLIUM_THREAD=0` does not help) while llvmpipe passed 5 of 5; the GPU stays optional
  through environment variables passed on by `wsl.py`, and the GPU criterion moves to the real Arch machine and the
  VM.
- **D16**: The LAN session covers only the original on Windows against the real Arch machine, in both roles; the VM
  leaves the LAN because VirtualBox offered no bridged adapter (changes D3).

## R11a: ARM64 on Linux

Goal: make the game compile for ARM64 and pass the headless net against the same `ref-sse`, without a Mac. R11
combines a new processor and a new OS; R11a solves the processor on Linux (cross-compiled, executed with QEMU),
leaving only macOS-specific work for R11b.

Decisions:
- **D1**: The `linux-arm64` build (`ARM64=1 LINUX=1 bash tools/build.sh`) is cross-compiled by Clang from x86-64 and
  executed with `qemu-aarch64` in WSL.
- **D2**: Only Clang, no GCC ARM64.
- **D3**: QEMU and libraries live in one folder (`~/nfs4-arm64`) obtained with `apt-get download` and extraction,
  without `sudo` or changes to WSL's apt.
- **D4**: On ARM64 `cc_cpuid` returns a fixed x86 processor with MMX, TSC, CMOV, SSE and SSE2.
- **D5**: The same `ref-sse` references are used, with no `--update` and no tolerance.
- **D6**: Real-time deadlines grow only under QEMU, through an environment variable; scripts do not change.
- **D7**: The x86-64 executables (Windows and Linux, `sdl` and `headless`) stay byte-identical to `master`.
- **D8**: Exception to D7: a threading error that also exists on x86-64 is fixed here in a separate commit with all
  nets.
- **D9**: Integer division by zero crashes the game on x86 but yields 0 on ARM; this is accepted and documented.
- **D10**: The lost wakeup on a full ring (H1 of A01), left unfixed in A01, is fixed here.

## A01: Stream race in the headless runtime

Goal: the safety net failed about once in four batteries for reasons unrelated to the change under test, always around
the video stream (`madstrm` to `stream_get`, seg165/seg168). The spec reproduces the race often, finds the cause with
probes, fixes it in the SDL and headless builds and leaves a stress mode for later thread and I/O changes.

Decisions:
- **D1**: A race confirmed in game code is fixed under `#if defined(NFS4_SDL) || defined(NFS4_HEADLESS)`, keeping the
  normal static exe byte-identical.
- **D2**: Single-core affinity stays in normal headless, as in the user's real game, and the stress run also uses it,
  unless T03 shows it alone causes the CPU starvation.
- **D3**: The stress mode is an option `--stress N` of `headless_check.py`, outside the standard battery.
- **D4**: "Resolved" means the stress reproduces the failure at a measured rate (at least one per 20 rounds) before
  the fix, and 0 failures in at least 200 rounds plus 10 standard batteries 16 of 16 after it.
- **D5**: Observe before fixing: T03 only records the cause in notes; fixes come afterwards, one per confirmed cause.
- **D6**: The watchdog and reserve clock run at `THREAD_PRIORITY_TIME_CRITICAL`, and the watchdog measures the
  deadline by the real clock.
- **D7**: Stress delays enter through the existing `HL_AIO_BEGIN/END` hook with a fixed seed per round and only with
  `NFS4H_STRESS` on.

## A02: AI autopilot for the player's car

Goal: scripts relied on keys recorded by a person. The game's own AI driving logic for opponents (`airace_*`,
`aitrack_*`) now drives the player's car, so scripts only handle menus and the race runs to the finish line by itself.
This was a proof of concept on a simple race, which the roadmap's wider script work was to build on.

Decisions:
- **D1**: Goal: replace hand recording; scripts navigate menus and the AI drives the race to the finish.
- **D2**: Two modes, mode 2 as default and mode 1 optional.
- **D3**: Mode 2 writes the bytes of the input ring (`g_remote_in`/`g_in_byte0`/`g_in_byte1`/`g_in_cmd`) in place of
  the controller, in `replay_record_player_input`, after `ctrlpoll_fetch_remote_state`.
- **D4**: Proof-of-concept scope: simple race, player 0, one racer; other modes, split screen and police are deferred.
- **D5**: In visible SDL: `[SDL] AutoDrive=0/1/2` (default 0) and a key to toggle it during a race (the key was
  changed by D11).
- **D6**: In headless: a script command `autodrive <0|1|2>` and the variable `NFS4H_AUTODRIVE`, default 0.
- **D7**: The code is the new `autodrive.c`, compiled only in headless and SDL builds, with hooks in game segments
  under the headless/SDL conditions.
- **D8**: In mode 2 the AI plan of the player's car runs with the game's generator state saved and restored.
- **D9**: The autopilot does not engage in network games or during replay.
- **D10**: The plan and controller are documented in `sonda.md` (T01) and the overview (T06).
- **D11**: The visible-SDL autopilot key is Pause/Break instead of F11 (replaces D5's key).

## A03: Organize the build folders and remove obsolete tools

Goal: rename the `build/` output folders, which still had names of finished stages, and delete about 20 tools from old
stages and from assembly. Only names change and dead code goes; the generated executables do not change.

Decisions:
- **D1**: New `build/` names: `static3s` to `sdl`, `static3` to `win32`, `static3hs` to `headless-sdl`, `static3h` to
  `headless-win32`, `static3p` to `poison`, `re` to `dll`, among others (backups move under `backups/`).
- **D2**: The difftest lives in `build/difftest/` with the current structure, and the old unused `build/difftest/` is
  deleted.
- **D3**: Unit tests go to `build/unit/<name>`.
- **D4**: `headless_fails` becomes `headless-fails`, matching the hyphen pattern.
- **D5**: The diary, specs, reviews and historical overview sections stay as they are; the handoff gets an old-to-new
  name table and the overview a short "build organization" section.
- **D6**: `asm_gen.py` stays as a consultation tool and the other assembly tools are removed.
- **D7**: `PE`, `align`, `read_map` and `undecorate` move to a new module, `tools/pe_image.py`, and `mkstatic.py` and
  `mkstatic2.py` are removed.
- **D8**: Finished conversion tools (`dref_convert`, `cbsym`, `fid_to_names`) are removed; the names and types tools
  stay.
- **D9**: `marks` and `BASE` move from `static3d2_survey.py` to `datasyms.py`.
- **D10**: The final list of removed tools (21): `build_static.sh`, `gen_static.py`, `mkstatic.py`,
  `build_static2.sh`, `mkstatic2.py`, `static_libc_cmp.py`, `static_inventory.py`, `static_rt_live.py`,
  `static_rt_refs.py`, `static3c_entries.py`, `static3c_rawaddr.py`, `static3c_survey.py`, `static3d2_survey.py`,
  `static3d3_survey.py`, `asm_inventory.py`, `asm_probe.py`, `static_asm.py`, `static_asm_cmp.py`, `dref_convert.py`,
  `cbsym.py` and `fid_to_names.py`.
- **D11**: Files generated by removed tools in `notes/nfs4/static/` stay as history; `entries.tsv` is still read by
  `asm_gen.py gen-entries`.
- **D12**: The skills stop asking for `asm_gen.py verify`.
- **D13**: (review 1) Tools were renamed, such as `build_static3.sh` to `build.sh`, `mkstatic3.py` to `mkstatic.py`,
  `build_re.sh` to `build_dll.sh`, `build_headless.sh` to `build_null_driver.sh`, `test_header.sh` to `test_types.sh`.

## A04: Separate config file for the SDL build

Goal: the SDL build and the original `nfs4.exe` shared `SaveData/config.dat`, so each swap of executable reset
resolution, view distance, horizon and widescreen. A separate config file lets the two keep video settings
independently; the original does not change.

Decisions:
- **D1**: The file name is configurable in `[SDL] ConfigFile=` of `nfs4.ini`, defaulting to `config_sdl.dat`.
- **D2**: It applies to visible SDL and headless SDL (everything under `NFS4_SDL`).
- **D3**: Without the SDL file, loading reads `config.dat`; saving always goes to the SDL file.
- **D4**: `ConfigFile` accepts only a file name inside `SaveData`; an empty value, one with `\`, `/`, `:` or `..`, or
  one over 64 characters falls back to the default with a log warning.
- **D5**: The Win32 build, the DLL and the difftest do not change; the new code is under `#ifdef NFS4_SDL` in seg103.
- **D6**: The net gets no `--update`; `headless_run.py` keeps the SDL file out of the sandbox, writes
  `ConfigFile=config_sdl.dat` into the sandbox ini and compares it with the snapshot's `config.dat` in channel `F`.
- **D7**: An SDL file of the wrong size follows the original rule: the game deletes it and restores defaults, with no
  retry with `config.dat`.

## A05: Data-block zeros out of the exe

Goal: the original declares 4.3 MB of `.bss` without storing it in the file, while our build wrote it, making the exe
over 7 MB. This restores the split between initialized data and `.bss` in plain C, identical for PE, ELF and (planned)
Mach-O, with no post-link tool.

Decisions:
- **D1**: The data block goes to `.bss`, and a constant image of the initialized part (240 KB) is copied into it at
  startup.
- **D2**: A short manual test, Windows only; Linux relies on the headless net.
- **D3**: The copy is at the start of `nfs4_data_ptr_init()`, before the mirror pointers.
- **D4**: The struct of the initialized part comes from the same `nfs4_data_struct.h`, included a second time with a
  macro that renames it and stops at 0x5cb000, so no field is duplicated.
- **D5**: Compile-time assertions check that the image is 0x3c000 bytes and that `b_5cb000` is at 0x3c000.
- **D6**: `clang_pe_check.py` fails if the file's `.data` exceeds 1 MB.

## A06: Standard libc instead of the game's own libc

Goal: the game moves to the system libc, keeping only what the game truly needs of its own. About 1,000 lines of
80-bit x87 float conversion leave (macOS ARM64 has no x87), along with `#define`s over system headers that had caused
problems with mingw, glibc and C23.

Decisions:
- **D1**: The game uses the system `sprintf` and `sscanf`, accepting a last-digit text difference and `-0.00`.
- **D2**: The traces switch to the system `sprintf` in a separate commit with `ref-sse/` and `ref/` regenerated, after
  T01 gives 18 of 18 without `--update`.
- **D3**: What stays own gets an explicit name (`nfs4_fopen`, `nfs4_rand`...), and the `nfs4_libc.h` with `#define`s
  goes away.
- **D4**: `rand`/`srand` and `qsort` stay own.
- **D5**: Also staying own: `fopen`, `access`, `chmod`, `mkdir`, `rmdir`, `unlink`, `getcwd`, `getpid`, `time`,
  `stricmp`, `strupr`, `itoa`, `setenv`, `chsize`, `stackavail`, `_dos_getdiskfree`.
- **D6**: `exp`, `tan` and `acos` in `cc.h` stay as they are (changed by A07).
- **D7**: Formats with `l` become `%d`/`%X` at the call, with the format as a literal in the two cases that read it
  from data.
- **D8**: `fwprintf` and `wprintf` become `fprintf` and `printf`, and `plat_wprintf_flush` uses `vprintf`.
- **D9**: The `libc_cmp` probe keeps the `exp`/`tan`/`acos` groups against Open Watcom, and the text groups get the
  system output frozen, without the `s.edge` group.
- **D10**: A check at the end of the build flags a raw call in game code to a function from D4 or D5.

## A07: Product without x87

Goal: the product (Windows and Linux) computes in plain C with no x87 assembly and the same physics, which is what
`cc.h` still needed for macOS ARM64 apart from `cpuid`. The x87 verification build stays, with the assembly only in
it, and dead i686 branches go.

Decisions:
- **D1**: The 24-bit mode is imitated by a variable switched where the game switches the control word.
- **D2**: `sin`, `cos`, `tan`, `atan2`, `exp2` and `sqrt` come from the system libm.
- **D3**: An INI key keeps the 24-bit mode off so the two options can be compared externally.
- **D4**: The rest of the `cc.h` assembly also goes, except `cpuid`.
- **D5**: i686 leftovers leave the sources and the generated types.
- **D6**: The x87 verification build stays, with the existing assembly in a branch of its own; `ref/` and `CC_F32` do
  not change.
- **D7**: The mode variable is per thread and starts off.
- **D8**: The key is `[SDL] Precision24`, default `1`, read once at startup; `0` is only a comparison tool, with no
  net guarantee.
- **D9**: The C `cc_fistp` returns 0x80000000 for out-of-range values or NaN, as x87 does.
- **D10**: `cc_fcopy` copies the bits, so a signaling NaN no longer becomes quiet.
- **D11**: A check at the end of the build fails if the product contains x87 outside system initialization.

## A09: Focused scripts for untested screens

Goal: the headless net only guards code that runs. This spec puts under the net options and screens that no script
executed and adds commands (`focus`, `click`, `answer`) that make such scripts short to write.

Decisions:
- **D1**: Direct-focus commands are added to headless for new scripts that exercise what the net does not.
- **D2**: Force feedback is out: the `force` and `psforce` screens and the `ffb` code.
- **D3**: `focus` moves the cursor and lets the menu itself select; it does not write the selection.
- **D4**: The target is the codelink, `#index` or `>screen`.
- **D5**: The 18 existing scripts stay as they are.
- **D6**: Lists, sliders and texts still use keys after `focus`; real mouse clicks stay out.
- **D7**: New references in `ref/` come from the current x87 build; the 18 frozen ones do not change.
- **D8**: A defect found in `src/game` is recorded and taken to the user, not fixed here.
- **D9**: A new script enters only if it executes code that the others do not.
- **D10**: In T08 the snapshot profile enters only in `CIRCUIT1`: the script creates a new profile and uses its
  `CIRCUIT0`.
- **D11**: In final verification `car_screens`, `save_names` and `career_screens` diverge in channel R on GCC (Windows
  and Linux) and ARM64; this is recorded, references do not change and the cause goes to A10.

## A10: Return value of void functions called through pointers

Goal: three scripts from A09 gave different traces on GCC and ARM64. The probe showed the product (Clang `-O2`) was
wrong: the showroom light sequence froze in a pattern, while in the original it advances. The spec fixes the defect,
audits other `void` functions called through pointers and brings the six nets to 25 of 25.

Decisions:
- **D1**: Scope: fix the two functions of seg037 and audit other `void` functions called through pointers, fixing
  those with the same defect.
- **D2**: The fix imitates the original: the function returns the value left in EAX by the last call (`unsigned int`
  and `return f(init);`), with the signature in `names.tsv`.
- **D3**: The `ref-sse` of the three scripts is updated with `--update`, justified because x87 does not change and GCC
  and ARM64 already gave the new traces.
- **D4**: The audit covers the 99 functions of the block tables and the 35 stored as pointers in code, with the result
  in `auditoria.md`.
- **D5**: The original EAX is read with `tools/disasm_orig.py` (consultation only), together with the use of the
  return value in recompiled code.
- **D6**: The Ghidra project is not reapplied; only `names.tsv` and `nfs4_funcs.h` change.
- **D7**: The trap goes into `HANDOFF.md` and one line of `AGENTS.md`: a `void` function called through a pointer that
  expects a value returns, in the original, the leftover EAX.
- **D8**: The audit covers every `void` function used as a value, not only the 134 in the survey: 370 in total (block
  words and vectors, casts, direct passing, local `void` functions).

## A12: Source folders by area

Goal: the 471 recompiled sources sat flat in `src/game/` (183 from the game and 288 from EA libraries) and `src/re`
mixed the exe start, libc, autopilot and headless code. The reorganization separates the game, the libraries and the
platform so it is clear where macOS port work goes. Behavior does not change and the exe stays identical.

Decisions:
- **D1**: Reorganize the whole `src/` tree in one item, with one commit per area.
- **D2**: The game (seg 000-182) goes to `src/game/<area>/` with 10 areas: `frontend`, `ai`, `race`, `render`, `hud`,
  `audio`, `net`, `input`, `db`, `core`.
- **D3**: The EA online service and its screens (nps, netscore, logon, persona, lobby, room, npsq) stay in `game/net`.
- **D4**: The database and file formats (cdb, cardb, carspec, gamedata, cfgtbl, csv, bigf, viv) stay in `game/db`.
- **D5**: Input (ctrlin, ctrlpoll, ctrlpreset, dinput, mouse, ffb, inpsync, input_to_car) goes to `game/input`; the
  `ctrlcfg` screen goes to `frontend`.
- **D6**: mad, madstrm and vidwall go to `game/render`; the stream (video and sound I/O) goes to `game/core`.
- **D7**: The EA libraries (seg 183 and up) go to `src/lib/<area>/` with 7 areas: `plat`, `gfx`, `snd`, `net`,
  `video`, `math`, `rt`.
- **D8**: Classification is by function names and use, and doubts go to the user before the first move.
- **D9**: File names (`segNNN_slug.c`) do not change; the folder comes from a new `dir` column in `segnames.tsv`,
  moved by `segnames.py apply` with `git mv`.
- **D10**: New code is organized by role: `src/sdl` becomes `src/platform`, `src/runtime` keeps `static_main.c`,
  `nfs4_libc.c`, `x87_shim.c` and `autodrive.c`, `src/headless` keeps the headless runtime, and `src/re` disappears.
- **D11**: Headers are organized by role: common ones in `src/include`, platform ones in `src/include/platform`, and
  data and generated ones in `src/include/data` (with `nfs4_types.h` generated into it).
- **D12**: The 9 sources of `src/test` go to `tests/unit/src/`.
- **D13**: `src/data` and `src/res` do not change.
- **D14**: CMake finds the game and libraries by recursive GLOB sorted by file name (CMake 3.18 or newer).
- **D15**: Tools ask `segnames.py` for the list (recursive in both trees) and fail if they find fewer than 471 segments.
- **D16**: Only living documents are updated (AGENTS, HANDOFF, overview, roadmap, agent prompts, skills and header
  comments); specs, reviews and diary stay as history.
- **D17**: Criterion: all exes byte-identical to `master` in each commit that moves files.
- **D18**: The four doubts from T01 go with the recommended option (chat, netmenu, menucom and patchui in `game/net`;
  airadio and copter in `game/ai`; thrashed and fontes in `game/frontend`; cameras in `render`, ovlpanel in `hud`,
  pause in `frontend`).
- **D19**: In review the recording-mode header string in `headless.c` loses its path, so the headless exes change on
  purpose only in that string (exception to D17).

## A13: A race from the command line

Goal: reach any track, car and place of a race with one command and get a result that is easy to read, for debugging and
quick tests. The base of a later debugging server (A14).

Decisions:
- **D1**: It exists in the product and in the headless build; without arguments the game behaves as before.
- **D2**: Options: surroundings, opponents, Hot Pursuit and split screen, besides track, car, laps and direction.
- **D3**: Debugging: start at a node, a frame saved at a tick, an automatic end with a summary, a sweep over many races.
- **D4**: After the race, the results and the menus; `--exit` ends the game.
- **D5**: The player's saved options do not change.
- **D6**: The debugging server is another spec.
- **D7**: The original's `-PatchRestart` (nothing read it) and `-D3D<n>` (the monitor, which `ThrashDriver=name@n` also
  sets) go, with the message box of the usage.
- **D8**: The code is in `src/runtime/quickrace.c`, with small hooks in the game's segments.
- **D9**: A wrong argument ends the game with exit code 2 and a message, never a window.
- **D10**: What is not given has a fixed default, not the player's; controls, video and sound stay the player's.
- **D11**: Such a race records and unlocks nothing.
- **D12**: `--seed` and `--auto` (the autopilot) repeat and finish a race with nobody at the wheel.
- **D13**: The network and the sweep run several scripts at the same time, each in its own sandbox.
- **D14**: The default seed is fixed.

## A14: A debugging server

Goal: a live session of the game for an agent: stop at a point, read and change the state, see the screen, press keys, and
find the first tick where two runs part.

Decisions:
- **D1**: The channel is only in the headless build; the product stays byte for byte the same.
- **D2**: It works hidden, and in the window while the user plays, with mouse and controllers.
- **D3**: It stops only between ticks, at a tick or by a condition, never inside a function.
- **D4**: The Windows builds (Clang, GCC, x87) and a kept executable of another version.
- **D5**: Going back to a tick plays the race again, only hidden.
- **D6**: The game only stops, goes on, reads and writes memory, runs a script command and saves the screen; names, types and
  comparison are in Python.
- **D7**: TCP on 127.0.0.1, a free port and a random token; nothing listens without `NFS4H_DEBUG`.
- **D8**: The server is Python with the standard library only.
- **D9**: The conditions are checked inside the game.
- **D10**: It writes only while the game is stopped, and the session keeps what was written.
- **D11**: Every session has a sandbox; the player's SaveData is never touched.
- **D12**: The window is opened only after asking the user.

## A15: High-resolution texture packs

Goal: draw images from a folder in the place of the game's textures, and everything needed to make them: the dump, the building
and checking of a pack, and a guide that an agent can follow alone.

Decisions:
- **D1**: Packs made from the game's art are private; the repository has only the code, the tools and the guide.
- **D2**: Any method of making the images, chosen per texture; no program is required or included.
- **D3**: Track, sky, cars, effects, HUD and dashboard. Menus and loading screens, which come in pieces of 32x32, are left out.
- **D4**: A texture is known by its hash only; several packs with priority; PNG and DDS (BC1, BC3, BC7); read in the background.
- **D5**: One image for every color of a car, with a mask of the paint.
- **D6**: The dump, a key to reload and a key to compare.
- **D8**: The checking is in `texpack.py`, so an agent finds its mistakes without the game.
- **D9**: One call in the game code (`seg125_mrc.c`) for the paint; everything else is in the driver.
- **D10**: The mask is the alpha of the game's own TGA files; the brightness of the paint comes from the blue channel.
- **D11**: The painted images are PNG only, because the driver needs their pixels.
- **D12**: The hash (FNV-1a, 64 bits) is of the converted pixels, so it can be computed again from a PNG of the dump.
- **D13**: Alt+T and Alt+R: every F key has a use in the game.
- **D14**: The images stay in a cache from one screen to the next.
- **D15**: A pack comes from anybody: paths stay inside its folder, sizes are limited, and a bad file only gives a message.
- **Afterwards**: `TexturePacks` is the folder of the packs, no longer a list, and `TexturePackDir` is gone. The packs load in
  alphabetical order and the last one wins (`10_tracks_hd`, `90_cars_hd`). `pack.ini` is optional: `<hash>.png` is enough.

## A17: Texture packs in folders

Goal: find, change or take out the textures of one car or track without opening hundreds of files named by a hash.

Decisions:
- **D1**: A name for people may come before the hash: `dash.<hash>.png`. `<hash>.png` alone still works.
- **D2**, **D4**: `texpack.py` writes `Cars/<car>` and `Tracks/<track>`, as in the game's `Data`; what several tracks have is in
  `Tracks/Shared`.
- **D5**, **D7**: The game reads any folder, up to 8 deep, and gives no meaning to its name; a point in front hides it.
- **D6**: A texture twice in a pack: the last path in alphabetical order, with a message in the log.
- **D8**, **D9**: `pack.ini` is only read in the folder of the pack, and only that folder tells whether it is a pack.
- **D10**: A picture that several cars have is there once, in the first of them.
- **D12**: Each form of a picture (the clothes of the drivers, the police not painted) keeps an image of its own.
- **D14**, **D15**: The size of the images made by hand is a setting of the recipe (`resize`); the files in `manual/` keep theirs.
