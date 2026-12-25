# Architecture

This document describes how the `nfs4` source tree is organised and the rules the code follows. It is the map for
anyone who wants to read, build or change the code. The story of how the project got here (the specs `R01`...`R11a`
and `A01`...`A12`, and the decisions inside them, written like "spec R09b D28") is in `docs/history.md`.

Contents:

1. Overview
2. Source layout
3. The data block
4. The 64-bit layout
5. Floating point
6. The C library
7. The platform layer (SDL3)
8. Calling-convention pitfalls
9. Conventions
10. Known pitfalls

## 1. Overview

The project is a decompilation of **Need for Speed: High Stakes** (PC, 1999; `nfs4.exe` build 4.50, patched with the
community "Modern Patch"). The result is C source that builds a native 64-bit executable on SDL3. It runs on Windows
and Linux, x86-64 and ARM64 (Linux). It needs the data files of an installed copy of the game; the repository holds
no game assets.

How the source came from the original executable:

- **The analysis** was done in Ghidra. The original code uses the Watcom 11 register convention, `__watcall`, which
  Ghidra does not know. A custom prototype was added (see section 8), the functions were classified, parameters were
  recovered (including floats and extra arguments that go on the stack), and the functions and data were named by hand
  and by agents. The names, signatures and structs live in the tables under `symbols/` (section 2).
- **The segmentation.** The original was linked from 643 object files (`.obj`), in alphabetical order of file name.
  The functions between two object boundaries form a *link segment*, numbered in link order. Segments 0-182 are the
  game itself. Segments 183-642 are the EA libraries linked into it: files, timers, threads, graphics surfaces, the
  THRASH render interface, the sound engine, sockets, the MAD video decoder, vector and matrix math, and leftovers of
  the Watcom runtime. The recompiled source has one C file per segment, `segNNN_slug.c`, so the link order of the
  original is kept.
- **The recompilation.** Each function was rewritten in C from the pseudocode and checked against the disassembly of
  the original. The code is all C. The build has no assembly source and no `naked` functions. (The first versions of
  the project kept hand-written assembly and a patched `nfs4.exe`; those were removed, and the last commits that still
  had them are the tags `compat-original`, `ow-final` and `i686-final`.)
- **The safety net.** The code cannot be tested by comparing function by function against the original any more, so
  the project replaced differential testing with a *headless regression network* (spec R02): the game runs without a
  window from scripts (`tests/headless/*.txt`), and the traces it produces (menus, car state, render hashes, audio
  and file activity, among other channels) are compared with stored references. The network is the guarantee that a
  change did not alter behaviour. A change that alters the references on purpose needs a justification.
- **64 bits.** Spec R09a cleaned the code of pointer-as-integer use, R09b made the game run as x86-64 while keeping
  the i686 object layout (pointers live in a separate block, section 4), and R09c made x86-64 the product and removed
  the 32-bit build. Spec R10 ported to Linux and R11a to ARM64.
- **The platform.** The Windows API, DirectInput, Winsock, the THRASH video drivers (DLLs in the original) and the EA
  sound drivers are replaced by SDL3 (section 7). The video driver is built into the executable.
- **No assembly.** The product contains no x87 instructions. The only inline assembly is in `src/include/cc.h`
  (section 5).

## 2. Source layout

```
src/
  game/<area>/segNNN_slug.c   the game, link segments 0-182
  lib/<area>/segNNN_slug.c    the EA libraries, link segments 183-642
  data/                       the data of the game (nfs4_data.c) and the pointer mirror (nfs4_data_ptr.c)
  include/                    the headers shared by the game
    platform/                 plat_*.h, sdl_plat.h, sdl_video.h
    data/                     headers about the data block, mostly generated
  runtime/                    program start, the game's own libc functions, the SSE shim, the autopilot,
                              the races of the command line
  platform/                   the SDL3 platform layer
  headless/                   the headless mode
  res/                        resources of the executable (nfs4.rc, the icon)
symbols/                      the tables the code and headers are generated from
tests/headless/               headless scripts and reference traces
tests/unit/                   unit tests (unit_tests.cmake, src/, frozen outputs in ref/)
tools/                        generators, build, checks, debugging
cmake/                        toolchain files
CMakeLists.txt                the build
```

### Source files by area

The areas come from spec A12. The folder of each segment is the `dir` column of `symbols/segnames.tsv`.

The game, `src/game/`:

- `frontend/`: the screens and widgets of the menus (career, garage, options, lists, fonts, the 2D drawing layer).
- `ai/`: the drivers, the police, traffic, the helicopter, the police radio.
- `race/`: the simulation: tick, rigid bodies, collision, cars, props, ghost, replay, standings.
- `render/`: the 3D side: track world, cameras, textures, effects, particles, sky, rain, the MAD video, the video wall.
- `hud/`: what is drawn over the race: HUD, dashboard, minimap, the results panel.
- `audio/`: the game's own sound: engine, siren, race sounds.
- `net/`: all networking: the EA online service and its screens, LAN, chat, car exchange, the patch.
- `input/`: controls, DirectInput, mouse, force feedback (the part the SDL layer replaces).
- `db/`: persistent data and formats: cdb, cardb, carspec, gamedata, cfgtbl, csv, bigf, viv.
- `core/`: the rest: main, heap, exceptions, tick, streaming, utilities (list, cblist, rand, vmath, quat).

The libraries, `src/lib/`:

- `plat/`: files, timers, threads, memory, keyboard, asynchronous I/O.
- `gfx/`: surfaces, blit, pixels, fonts, images (fsh, shp, tga), THRASH, vid/vidwnd/screen, palette.
- `snd/`: the sound engine: banks, voices, mixers, resampling, ADPCM/LPC/PCM decoders.
- `net/`: transport: sockets, IPX, TCP, modem, serial, layers.
- `video/`: the MAD decoder and YUV.
- `math/`: matrices, vectors, fixed-point sine and cosine.
- `rt/`: leftovers of the Watcom runtime.

The other source folders:

- `src/data/nfs4_data.c`: the data of the game (section 3). It is source, edited by hand.
- `src/data/nfs4_data_ptr.c`: the pointer mirror of the data block and the helpers behind the macros of `ptr64.h`.
- `src/include/`: `nfs4.h` (the common header every segment includes first), `re.h`, `cc.h` (the compiler layer and
  the only inline assembly), `ptr64.h`, `nfs4_libc.h`, `mmx_emu.h`, `autodrive.h`, `x87_shim.h`.
- `src/include/platform/`: `plat_cc.h`, `plat_io.h`, `plat_ini.h`, `plat_net.h`, `plat_sys.h`, `plat_sigctx.h`,
  `plat_win32.h`, `sdl_plat.h`, `sdl_video.h`.
- `src/include/data/`: `nfs4_data.h`, `nfs4_data_struct.h`, `nfs4_data_fields.h`, `nfs4_data_ptr.h`, `nfs4_funcs.h`,
  `nfs4_globals.h`, `nfs4_types.h`.
- `src/runtime/`: `static_main.c` (the start of the program), `nfs4_libc.c` (the libc functions that belong to the
  game), `x87_shim.c` (the SSE shim of the x87 verification build), `autodrive.c` (the AI autopilot), `quickrace.c` (the
  command line: a race without the menus, docs/testing.md section 9).
- `src/platform/`: the SDL3 layer (section 7): `sdl_plat.c` (window, input, rumble, settings), `sdl_video.c` (the
  video driver), `sdl_snd.c`, `sdl_net.c`, `sdl_file.c`, `sdl_ini.c`, `sdl_sys.c`, `sdl_thread.c`, plus
  `sdl_win32.c` and `sdl_posix.c`.
- `src/headless/`: `headless.c`, `headless_game.c`, `hl_posix.h` (the runtime of the headless mode), `hl_debug.c` (its
  debugging channel, spec A14) and `nullthrash.c` (the null video driver).
- `src/res/`: `nfs4.rc` and the icon. The icon is original artwork, not the one in `nfs4.exe`.

### Finding the file of a segment

Segment numbers are the key used everywhere. In notes and comments, "`segNNN.c`" means "the file of segment NNN".

```
python -I tools/segnames.py path 120      # prints the file of segment 120 (or the name a new file would get)
python -I tools/segnames.py check         # files whose name or folder differs from the table
python -I tools/segnames.py apply         # renames and moves files to match the table
python -I tools/segnames.py propose       # adds rows for segments that have no row yet
```

To change a slug or the folder of a segment, edit the `slug` or `dir` column of `symbols/segnames.tsv` and run
`segnames.py apply`. No tool looks for a segment in a fixed folder: they go through `segnames.py` (`seg_path`,
`game_sources()`). `game_sources()` fails if it finds fewer than 471 game sources, so a check cannot pass by reading
nothing. The CMake build finds the game sources with `GLOB_RECURSE` and orders them by file name, not by path, which
keeps the link order of the original.

### The tables in `symbols/`

`symbols/` was called `notes/nfs4/` in the history of the original repository and in older comments and specs; read
`notes/nfs4/X` as `symbols/X`.

- `names.tsv`: names, calling conventions and C signatures of the functions, by original address. Columns:
  `address, name, convention, signature, confidence, evidence`. The signature is C without the convention keyword.
  The file is not sorted by address: append new rows at the end.
- `segnames.tsv`: the slug and the folder (`dir`) of each segment's source file.
- `types/*.tsv`: the structs (columns `struct, offset, type, name, confidence, evidence`; a row `size` declares the
  struct). `types/ptr64.tsv` describes objects that have no type of their own but hold pointers.
  `types/nfs4_types_check.c` holds the layout assertions generated from them.
- `static/datasyms.tsv`: the names of the data of the data block (address, name, type, origin, uses, aliases).
- `static/libc_names.txt`: the frozen list of the libc names that the game's headers used to declare; a new libc name
  in `names.tsv` is added to it by hand.
- `static/notaddr.tsv`: data names that are not plain addresses.
- `ptr64/slots.tsv`: every place in code that reads or writes a pointer stored in a fixed layout (section 4).
- `ptr64/data_ptr.tsv`: the pointer words of the data block and the objects that get a mirror.
- `ptr64/families.tsv`: families of struct variants that share one pointer block.
- `globals.agents.tsv` and `globals.dynimports.tsv`: named globals. In the `type` column, `stdcall:N` becomes a typed
  function pointer, `ptr` a pointer, and empty is only a label. The pointers to functions of dynamically loaded DLLs
  (`p_THRASH_*`, `p_iSND*`, `p_NPS*`) are in the second file.

### Generated headers

These are never edited by hand. Edit the source table and run the generator (the build runs most of them).

- `src/include/data/nfs4_funcs.h`: the prototypes of all named functions, from `names.tsv` (and the signature
  corrections). Made by `python -I tools/gen_re.py protos`, which the build calls. It is test-compiled in Clang.
- `src/include/data/nfs4_globals.h`: the named, typed globals, from the `globals.*.tsv` tables, by
  `python -I tools/gen_re.py globals`. Globals without a name use a `DAT_x` macro over the data block.
- `src/include/data/nfs4_types.h`: the structs and the 64-bit layout constants, from `symbols/types/*.tsv`, by
  `python -I tools/merge_types.py header`.
- `src/include/data/nfs4_data.h`: the names of the data, from `symbols/static/datasyms.tsv`, by
  `python -I tools/datasyms.py header`.
- `src/include/data/nfs4_data_ptr.h` and the mirror part of `src/data/nfs4_data_ptr.c`: from
  `symbols/ptr64/data_ptr.tsv`, by `python -I tools/data_ptr64.py apply` (`check` verifies).

`nfs4_data_struct.h` and `nfs4_data_fields.h` are source files since spec R08a, not generated (see section 3).
Renaming a datum means editing `datasyms.tsv` and also those files and `nfs4_data.c`.

The source of truth for names and structs is always the table, never the generated file. The same tables were applied to the Ghidra project during the analysis.

## 3. The data block

The `.idata`, `.data` and `.bss` sections of the original executable (4.56 MB) are one packed C struct,
`nfs4_data_org`, with the original layout and offsets. It is declared in `src/include/data/nfs4_data_struct.h` and
defined in `src/data/nfs4_data.c`. The headers `nfs4_data_fields.h` and `nfs4_data.h` give every datum its name.

- **Where it lives.** The whole object is in `.bss` (spec A05). The values of the initialised part (the original
  `.idata` and `.data`, 0x3c000 bytes) are a separate constant, `nfs4_data_init`, whose type
  `struct nfs4_data_init_t` is made from the same field list cut at the `.bss` boundary (`nfs4_data.c` includes the
  struct header a second time with `NFS4_DATA_INIT_PART`; assertions check the size and the cut).
- **Initialisation.** `nfs4_data_ptr_init()` copies the image into the block. It is the first thing `main` does (in the
  headless build, after `hl_reserve_low`). **Nothing may read the block before that.** To change an initial value,
  edit `nfs4_data_init`; a `.bss` field cannot have an initial value.
- **Size.** The executables are small because the zeros are not in the file. `tools/clang_pe_check.py` fails if the
  `.data` section in the file is over 1 MB.
- **It is plain C**, so it works the same in PE and ELF.
- **References are by name.** Code uses the name of the datum. When the address is needed as a number it is
  `(uintptr_t)&name`, and a read through that number is `(*(type *)(r))`. A function used as a value is
  `(uintptr_t)name`. Numeric addresses are never written in code. An object chosen at run time is also reached by
  name plus offset.
- **Pointers in the block.** On x86-64 each pointer word of the block has an 8-byte place in the mirror
  `nfs4_data_ptr` (section 4). The name of a pointer word reads the mirror; `NFS4_BLK(name)` gives the address in the
  block instead.
- **Renaming a datum.** `symbols/static/datasyms.tsv` is the table of names. After editing it, regenerate the header
  with `python -I tools/datasyms.py header` and edit `nfs4_data.c`, `nfs4_data_struct.h` and `nfs4_data_fields.h` too.
  `tools/datasyms.py` also has `convert` (turn `DATA(type, 0xaddr)` into names), `left` (what is still written as an
  address) and `rename`.

The game's own data (the contents of the `.data` section) is derived from the original executable and belongs to its
rights holders; see `NOTICE`.

## 4. The 64-bit layout

The game was written for 32-bit pointers, and its data files and objects hard-code 4-byte pointer slots and sizes.
The solution (specs R09a, R09b, R09c):

- **R09a** made the source clean for 64 bits: no conversion between pointers and integers anywhere. The four
  pointer-to-integer conversions are `-Werror` in the build.
- **R09b** gave the objects the **i686 layout everywhere**, with the pointers moved out of the way: each object keeps
  its 32-bit body, with a 4-byte marker where a pointer used to be, and the pointers of a type `T` live in a block of
  8-byte entries placed at a fixed distance from the object (`D_T`), in the order of their i686 offsets. The offsets of
  fields that are not pointers do not change, so size constants, `memcpy` of whole objects, and files that were
  written for the original keep their meaning. The distance is the same for a standalone object and for the same
  type embedded in another (spec R09b D28).
- **R09c** made x86-64 the product and removed the i686 build. The macros kept their form; only the x86-64 path
  exists today.

The macros are in `src/include/ptr64.h`. The constants they use (`P64S_<T>`, `P64_<T>_<off>`, `P64F_<T>_<field>`) are
generated into `nfs4_types.h` by `tools/merge_types.py header` from `symbols/types/*.tsv`.

- `PSLOT(T, p, 0xoff)`: the place of the pointer that, in the original, sits at `p + 0xoff` in an object of type `T`.
  The offset must be a literal in lowercase hex, one token. It is read and written as `*(X **)PSLOT(...)`. An offset
  that is not a pointer slot of `T` does not compile.
- `PSLOTN(T, p, 0xoff, i)`: element `i` of an array of pointers that starts at that offset.
- `PFIELD(T, p, field)`: a pointer field of a `T` by name. It is `p->field` except for a type embedded in another
  struct, whose pointers are not C members.
- `PSIZE(T)`: the size of a `T` object, pointers included.
- `PCOPY`, `PCLEARED`, `PCLEARED_RANGE`, `PVAR`, `PSLOT_RT` (an offset known only at run time): copy, clear, and so on,
  for objects with pointers.
- For the data block (spec R09b D31): `PSLOT_DATA(address in the block)` for a pointer word reached by arithmetic past
  a name, `NFS4_BLK(name)` for the block address of a name, `DFIELD(T, f)` for a pointer member of a C struct laid
  over a table of the block (a 4-byte marker) and `DPTR(T, lv)` for that member read and written in its place in the
  mirror, as in `DPTR(void *, tbl[i].buf)`. After a `memset` or `memclear` of block words, `DATA_CLEARED(p, n)` clears
  the mirror too; `DATA_MOVED` is its counterpart for moves.
- For buffers with the layout of a file (track, engine, sound bank, sample header, `Mrc`; spec R09b D36):
  `PSLOT_BUF(base, address)` and `BUF_COPY`. A side table holds the pointers. `mem_free` drops the side entries of a
  buffer.
- Generic lists: `ELINK` and `ELIST_SLOT` (D34), the link of nodes and the header of lists.

The data block follows the same idea: every pointer word has its place in the mirror `nfs4_data_ptr` at twice its
offset. The objects of structs with pointers that lie in the block (the copters and props of their pools, tables)
are moved out to `nfs4_obj_*` variables. The list of what is a pointer word, an object, a `mirror` (the initial values
of a name point at words of the mirror) or a `body` (a range whose values pointing into an object keep the i686
offset) is `symbols/ptr64/data_ptr.tsv`; `python -I tools/data_ptr64.py apply` regenerates the mirror, `check`
verifies it.

### Rules for new code

- **A pointer is stored in a pointer**, never in an `int`. An object read by raw offset is a `char *` (a local) or
  `void *` (a parameter that receives different objects). Raw arithmetic is only on byte pointers: on a `Car *`,
  `p + 0x98` moves 0x98 structs.
- **A fixed-layout place that holds a pointer** (an `int` field of a struct, a word of the data block, a file
  buffer) is read and written by the pointer type, including the null test and the clearing, and is registered in
  `symbols/ptr64/slots.tsv`. Use the macros above for every pointer of a game object.
- **Never read or write a pointer slot as `int`.** The compiler does not warn, and the x86-64 build diverges. It was
  the most hidden cause of divergence in spec R09b: raw macros such as `BI(p, 0x1a8) = 0` or
  `*(int *)(p + 0x5c)` on a slot that holds a pointer.
- **A `memset` or `memclear` starting at `&obj->pointer_field`** clears the pointer block, because the member lives
  there. Use the i686 offset and `PCLEARED_RANGE`.
- **The address of a name that reads the mirror** (`nfs4_data_ptr.h`) is the address of the mirror. To store or pass
  the address of a table of the block, use `NFS4_BLK`.
- **`PSLOT_DATA` refuses an address whose target is 8 bytes** at compile time: pointer-step arithmetic
  (`(Car **)grp + k`, `char **p; p + k`) misses the word of the block. Use the i686 step
  (`(unsigned int *)p + k`).
- **Comparisons**: pointers of the same object as pointers; pointers of different objects through `uintptr_t`.
- **Driver interfaces** (THRASH, sound): the value of `THRASH_setstate` is `intptr_t` (states 0x13 and 0x19 carry
  pointers), and the HWND goes as `void *`.
- **Sizes**: do not write the i686 size of an object. Use `PSIZE(T)` or `sizeof`.
- **Quirks of the original**: where a function returns a pointer in EAX that nobody uses, the return type is
  `uintptr_t`.

### Tools

- `python -I tools/ptr64_scan.py scan|update|check|list [files...]`: scan the source for pointer places, rewrite
  `symbols/ptr64/slots.tsv`, count by class and state (exit status 1 if a place is pending), list pending sites. Run
  `check` and expect no pending place after any change that touches pointers, game objects or the data block.
- `python -I tools/ptr64_check.py --agent NAME files...`: checks a set of files (x86-64 build without errors, no
  pending places).
- `python -I tools/data_ptr64.py apply|check`: the mirror of the data block.
- `bash tools/test_types.sh` and `bash tools/test_ptr64.sh`: layout and macro tests.
- Compare two builds side by side with probes when a divergence is hard to find. What worked: dumping the bytes of the
  car bodies each tick (the first differing field points at the cause), the per-frame log of the null driver
  (`NULLTHRASH_FRAMELOG`) and the return address of each `THRASH_*` call.

## 5. Floating point

The original is x87 code, and the game simulates with the x87 control word set to **24-bit precision**: every
intermediate result is rounded to `float`. Physics, replays and the regression traces depend on that.

- **The product** is compiled for SSE (the Clang x86-64 build, game code at `-O2`; GCC x86-64 as a cross-check). In
  SSE each operation rounds in its own type, so there is no hidden precision, and at `-O2` the network gave exact
  traces (spec R09c D41).
- **The 24-bit mode, `cc_prec24`.** The game switches to 24 bits in the simulation and back to full precision in the
  menus, the loading screen and frame drawing. In the product the `cc_fpu_*` functions, called at the same points, set
  `cc_prec24` (one flag per thread, off at start). While it is on, `sqrt`, `exp`, `acos` and the reciprocal inside
  `cc_scale3_recip` round to `float`. That mode, not the math library, keeps the physics, the traces and the replays.
  Use the functions of `cc.h`, never raw `sqrt` in game code. `[SDL] Precision24=0` (or `NFS4SDL_PRECISION24=0`) turns
  the mode off, only to compare: the physics is different.
- **The math library.** `sin`, `cos`, `tan`, `atan2`, `exp2` and `sqrt` of the system give the same `float` as the
  x87. `exp`, `tan` and `acos` stay in `cc.h`; with the library versions most of the scripts change physics.
  Angles in the game are measured in revolutions: `sin_rev` and `cos_rev` multiply by 2 pi.
- **Float to integer.** A cast `(int)x` truncates. Where the original has a `fistp` with no truncating call before it,
  the conversion rounds to nearest: use `cc_fistp(x)` (rounds through the 1.5 x 2^52 trick, gives 0x80000000 out of
  range or on NaN, like the x87). **Do not use `lrint`:** on mingw it compiles to an x87 `fistp`.
- **ARM64.** Out of range or NaN, x86 gives 0x80000000, while ARM saturates and gives 0 for NaN. Where the value comes
  from physics or a division, the code uses `cc_ftoi` / `cc_ftoi64`. Integer division by zero is an exception on x86
  and 0 on ARM; it does not happen in the regression scripts.
- **Inline assembly only in `src/include/cc.h`.** The header has two branches: the product's, in C over the system
  math library (only `cpuid` is assembly), and `CC_X87`, for the x87 verification build, with the instructions of the
  original. A new `cc.h` function needs both branches. `tools/nox87_check.py`, at the end of the build, fails if the
  executable contains x87 or MMX instructions (it names the function). `tools/static_noasm_check.py` fails if a `.asm`
  or a `naked` function appears in the game.
- **The x87 verification build** (`X87=1 HEADLESS=1 bash tools/build.sh`, folder `build/x87-headless-sdl`): x86-64
  with `-mno-sse` and `-O0`. It gives exactly the traces the 32-bit build gave (`tests/headless/ref/`, frozen). It
  is the link to the floats of the original: when the SSE traces differ from the references, the x87 build tells whether
  the difference is logic or only float. Run it whenever game code changes. It uses `src/runtime/x87_shim.c` (a shim
  compiled with SSE for the few external calls with a float argument: `floor`, `ceil`, `exp`, `fmod`, `pow`, text
  conversion) and `tools/x87_scan.py`. The game code in this build is `-O0` (spec R08b D33): at `-O1`/`-O2` LLVM keeps
  80-bit floats in registers after storing them to fields and globals, and the numbers drift from the original's.
  Local floats carry `CC_F32` (`volatile`); a
  comparison that depends on the NaN behaviour of the original uses `CC_ULT`; a copy of bits that are not floats
  (colours) is done as an integer, because the x87 `fld` turns a signalling NaN into a quiet one.
- **Two networks** (spec R09c D38): the product has references of its own, `tests/headless/ref-sse/` (Clang and GCC
  give identical traces); the x87 build compares with `tests/headless/ref/`. A reference update (`--update`) needs a
  justification; in `ref/` only when the x87 build shows the cause.

## 6. The C library

The game calls the system C library directly (`sprintf` and `sscanf` included). The exceptions are the functions whose
behaviour is part of the game; they have their own names, declared in `src/include/nfs4_libc.h` (handwritten) and
defined in `src/runtime/nfs4_libc.c`, and are called by those names:

- `nfs4_fopen` and the other path functions (`access`, `mkdir`, ... the ones that must translate Windows paths and
  directory separators),
- `nfs4_rand` and `nfs4_srand`: the Watcom LCG with seed 1 and a single state (only the main thread uses it),
- `nfs4_qsort`: the algorithm of the original, which orders equal elements the way the game depends on,
- `nfs4_time`: the clock of the headless mode (`nfs4_time_hook`),
- `nfs4_stricmp`, `strupr`, `itoa` and the Watcom extensions (`sdlw_*`),
- `nfs4_bcopy`: the game's own `bcopy` (it chooses the copy method from global flags; the glibc declares another).

`tools/libc_check.py`, at the end of the build, fails if a game function that has a game-specific name is called by its
bare libc name. A call like that compiles and may work on Windows.

Rules:

- `nfs4.h` is included **first** in every source file; it includes `nfs4_libc.h`.
- **No `%ld` or `%lX`** in formats. The game's `long` is 32 bits, but on Linux the system `long` has 8 bytes, and a
  `%ld` in `sscanf` writes 8 bytes into an `int`. Use `%d` and `%X`. The game's own `ow_vsscanf` strips a stray `l` from
  integer conversions when the system `long` is wider.
- **No `long` in new declarations.** In Win64 `long` has 4 bytes and on Linux 8. It was replaced by `int` /
  `unsigned int` everywhere in the game, the data block and the platform headers. `tools/lp64_check.py`, at the end
  of the build, fails on a new `long` outside a short list of exceptions (`nfs4_libc.c`, `sdl_win32.c`, one test).
- `strtok` keeps its state per process on glibc, not per thread. Only the main thread of the game uses it; code on
  other threads (the headless script reader) uses `strtok_r` / `strtok_s`.
- The glibc declares `sscanf` with an asm label and, in C23, makes `strstr` a generic macro that calls the bare name.
  `tools/gen_re.py` routes those declarations away (`GLIBC_ROUTED`, `GLIBC_C23_GENERIC`) so the game never silently
  gets the system function where it needs its own. `nm -u` on the game objects shows none of the names the game's libc
  assumes appearing bare.
- **Text of floats.** UCRT and glibc print the same text and round an exact tie to even; the original rounded up, and
  lost the sign of a negative that rounds to zero. Traces from before spec A06 differ in the last digit (0.000001).
- **Text mode on Linux.** `fopen` without `b` emulates the Windows text mode with `fopencookie`, unbuffered.
- **Constants.** On mingw and Linux string constants are read-only; in the original they were writable. An API that
  writes to an input argument crashes (the Windows `GetPrivateProfileStringA` writes a 0 into an empty key; the unit
  test passes copies).

## 7. The platform layer (SDL3)

The platform is SDL3, inside the executable. The game keeps calling the layers it always called (window messages,
DirectInput-style input, the THRASH render interface, the EA sound interface, Winsock-style sockets, `plat_*` file and
INI functions), and `src/platform/` implements them on SDL3. The headers are in `src/include/platform/`.

- **Window and events (`sdl_plat.c`).** The game's window thread (`win_thread_proc`, segment 271) calls
  `sdlp_window_create` and then `sdlp_get_message` in its loop, dispatching each message to `win_wndproc` as it did
  with `GetMessageA`. The layer makes those messages from SDL events: keys (with the PC scancode and the virtual key the
  game reads, plus `WM_CHAR`), text, the mouse, focus, move/size/expose, close, and the game's own posted messages.
  Alt+Enter switches between fullscreen and a window.
- **Input.** Keyboard, mouse and gamepads (`sdl_plat.c`). The game's force feedback is mapped to gamepad rumble
  (`SDL_RumbleGamepad`, 250 ms effects renewed while active; the spring of wheels is ignored).
- **Video (`sdl_video.c`).** The THRASH render driver is built into the executable on SDL3 and OpenGL 3.3 core; the
  original loaded driver DLLs (Glide through a wrapper, Direct3D). The game's own window is wrapped by SDL as a foreign
  window with an OpenGL context, and all THRASH calls come from the main thread. Windows 1 (front) and 2 (back) are two
  RGBA8 FBOs that share a depth buffer at the resolution of the mode; they persist across page flips (the loading
  screens rely on that). A page flip swaps them and presents the front, scaled to the client area (4:3,
  letterboxed) with the gamma of THRASH state 0x2e. Vertices are `D3DTLVERTEX`, and the shader rebuilds clip space
  from `1/rhw` (perspective-correct texture coordinates and fog). Textures are converted to 32-bit BGRA on update.
  The driver builds the mip levels of every texture itself (the game sends none), with the color weighted by alpha so
  that transparent texels do not bleed into the edges, and samples them with anisotropic filtering.
  The internal resolution can be scaled, with MSAA or FXAA. The game keeps blending on for everything; with MSAA, the
  cut-out textures of the scene (alpha 0 or 255: trees, fences, lamp posts) are drawn by alpha-to-coverage instead, so
  their soft edges do not write depth over what is drawn behind them later. They use a second copy of the texture, with
  the color extended into the transparent texels; the menus, the HUD, smoke and glass keep the blending.
  The game turns the texture filter off for images of more than 10 tiles (the title screen, the background and the wide
  bars of the menus). The driver puts those tiles together at the mode's size and scales the whole image with a filter,
  so it has neither blocks nor seams.
- **Texture packs (`sdl_texpack.c`, spec A15; [texture-packs.md](texture-packs.md)).** The driver gets pixels with no name, so a
  texture is known by the hash of its size and its converted pixels, computed on `tupdate` only when there are packs or a
  dump. Threads read the images (PNG or DDS); each flip sends some to the card, and they stay from one `treset` to the next
  within `TextureCacheMB`. The original texture is always uploaded too: it is drawn until the image is ready and with
  Alt+T. A car is painted by the game before the upload: `mrc_make_1555_image` (seg125) tells the driver the image before
  the paint and the four colors (`sdlv_tex_painted`), which the driver finds again by the painted content, so
  the dashboard, which uploads it by another path, works too.
- **Sound (`sdl_snd.c`), network (`sdl_net.c`), files (`sdl_file.c`), INI (`sdl_ini.c`), system (`sdl_sys.c`),
  threads (`sdl_thread.c`).** The network layer implements the Winsock calls the game uses; the contract is the frozen
  trace `tests/unit/ref/sdl_net.txt`, the same on both systems. The game's import table is not present in the SDL
  build: new SDL code must not call `IAT_*`; use the platform (`plat_sys.h`, `plat_net.h`).
- **`sdl_win32.c` and `sdl_posix.c`.** Everything that differs between Windows and Linux is in this pair.
  - `sdl_win32.c`: the guard against exceptions (see below), the single-instance lock, the Windows extensions.
  - `sdl_posix.c`: single instance with `flock`; the exception guard through signals (SIGSEGV, SIGBUS, SIGILL,
    SIGFPE) on an alternate stack, with a stack of guards per thread and `sigsetjmp` / `siglongjmp`, synthesising the
    `EXCEPTION_RECORD` / `CONTEXT` the game's filter reads; the heartbeat file the hang watcher uses; the libc
    extensions. Registers of a signal are read through `plat_sigctx.h`.
  - Headers: `plat_win32.h` supplies the Windows types, `CRITICAL_SECTION` (40 bytes, opaque), and the
    `EXCEPTION_RECORD` / `CONTEXT` of segment 42 in Win64 layouts; `plat_cc.h` makes `__stdcall` and `__cdecl` empty
    outside Windows; `plat_io.h` covers `io.h`, `direct.h` and `diskfree_t`.
  - **Paths.** On Linux `sdlf_path` (in `sdl_file.c`) turns `\` into `/`, removes the drive, and when the exact name
    does not exist finds each component without regard to case (an ambiguous name goes to the log). File, INI and
    libc path functions go through it. Paths that the platform gives back to the game keep their `\`.
  - **Network on Linux.** The POSIX branch of `sdl_net.c` translates Winsock: `WSAE*` per thread, `select` through
    `ppoll`, options and `hostent` in the layout the game reads. Only the TCP port 1030 of the host receives
    connections; a joining machine uses an ephemeral port.
- **Exception guard.** On Windows with Clang x86-64 it is `__try/__except` (`-fms-extensions` only in `sdl_win32.c`).
  GCC has no `__try`: there it is the top-level unhandled-exception filter with a per-thread stack of guards and a
  return by `__builtin_longjmp` (not the UCRT `longjmp`). With GCC a debugger sees the exception before the filter.
  `NFS4SDL_TESTCRASH=1` exercises the whole path in the game; `bash tools/test_sdl_exc.sh` tests both compilers.
- **Settings.** The game keeps reading `nfs4.ini` in the game folder. SDL-specific options are in a `[SDL]` section
  and can also be given as `NFS4SDL_<KEY>` in the environment (which wins). Those documented in the source:
  - `Window=1`: start in a window (default: fullscreen).
  - `WindowWidth`, `WindowHeight`: the client size of the window (default: 3/4 of the desktop height, 4:3).
  - `OpenGL=0`: do not create the window for OpenGL (the video driver needs it; default 1).
  - `Log=0`: no `nfs4_sdl.log`. The log records what the layers did (`video:`, `config:`, `net:` lines, ...).
  - `TickLog=1`: every 10 s, the intervals between the game's 128 Hz ticks in the log.
  - `AutoDrive=1|2`: the AI drives the player's car (spec A02, `src/runtime/autodrive.c`). 1 drives as an AI racer; 2
    plans and drives through the player's input. Default 0; not read by the headless build. Pause/Break turns it
    off and on in the race (with `AutoDrive=0` it turns mode 2 on).
  - `AutoDriveTune=k=v;k=v`: the controller of mode 2.
  - `Rumble=0`: no force feedback (default 1: the game's effects become rumble).
  - `RumbleGain=100`: the strength of the rumble, in percent, on top of the game's own force feedback settings.
  - `RumbleLog=1`: every effect, command and motor change in the log.
  - `Precision24=0`: the simulation without the 24-bit mode (section 5), only to compare.
  - `KeyLog=1`: every SDL key event in the log (outside Windows).
  - Video, read by `sdl_video.c` from `[SDL]` or from `SDL3THRASH_<KEY>` in the environment: `Scale` (internal
    resolution), `Render`, `MSAA` (samples; 0 or 1 is off, FXAA is the default), `FXAA`, `Anisotropy` (default
    16; 1 is mipmaps only, 0 is no mipmaps, as the original), `AlphaToCoverage` (default 1; needs `MSAA`, best at 4 or
    more), `SmoothImages` (default 1; 0 leaves the big menu images unfiltered), `VSync` (swap interval, default 1),
    `Dump` (a folder: write the presented frame as PNG) and `DumpEvery` (every N flips, default 30). Texture packs
    ([texture-packs.md](texture-packs.md)): `TexturePacks`, `TexturePackDir`, `TextureCacheMB`, `TextureDump`, `TextureDumpTag`.
  - `ThrashDll=<name>`: load the DLL of `drivers/<name>/` instead of the built-in driver (Windows).
  - `ConfigFile=<file>`: see the next item.
  - `[NFS4] ThrashDriver` is ignored by the SDL build (the file is shared with the original executable); in the
    headless build it selects the driver, `null` or `builtin`.
- **A separate configuration file (spec A04).** The SDL build reads and writes `SaveData/<ConfigFile>` (default
  `config_sdl.dat`, a bare file name; an invalid one falls back to the default with a warning). Without it, it reads the
  original `config.dat`. The reason: the THRASH driver type is stored at offset 0x118 of the file, and a different
  type makes the game reset the video mode, view distance, horizon and widescreen (`game_init_video_options`). The log
  says what it read (`config:`).
- **Threads and memory ordering (spec R11a T07).** The game passes data between threads through plain flags and
  pointers without a lock. x86 shows writes in order, so that works there; ARM64 does not. At those points the code
  has `MEM_PUBLISH()` before writing the flag and `MEM_CONSUME()` after reading it (`plat_cc.h`). On x86-64 they only
  stop the compiler from reordering; on ARM64 they are acquire and release fences. New code that hands data to another
  thread by a flag or a pointer without a lock must use them. Several races of the original were also fixed in all
  builds (stream, input ring, send thread): see `docs/history.md`.
- **The headless mode** (`src/headless/`): a build of the game with no window, with the null video driver
  (`nullthrash.c`, built into the executable on both systems), driven by scripts with commands such as `focus`,
  `click`, `answer`, `dismissui` (see the header comment of `headless.c`). On Linux it reserves the address space below
  4 GB at start (`hl_reserve_low`, so that a truncated pointer lands in inaccessible memory), and runs with
  `SDL_VIDEO_DRIVER=offscreen`, `SDL_AUDIO_DRIVER=dummy`.
- **Linux executable.** It is a PIE that the kernel loads above 4 GB: no address of the executable fits in 32 bits.
  Linux packaging and the start script are described in `tools/linux/README.txt`.

## 8. Calling-convention pitfalls

### `__watcall` (reading the original)

The original was built with Watcom 11, whose default convention is `__watcall`:

- integers and pointers go in EAX, EDX, EBX, ECX, in that order, and the rest on the stack;
- `float` and `double` go **always** on the stack, even when registers are free, and after the first float all later
  arguments are on the stack as well (the callee pops them with `ret N`);
- the return is in EAX, and in ST0 for floats (`float` if the original does `fstp dword` before returning, `double` if
  it returns ST0 without rounding);
- the callee preserves every register except EAX and the registers of its own parameters;
- a struct passed by value goes on the stack (the callee pops it, and all following arguments are on the stack too); a
  struct return uses a hidden pointer in ESI, returned in EAX.

This matters when reading the pseudocode or the disassembly of the original. The recompiled code uses the convention
of the compiler: the word `__watcall` no longer appears in the source. Some functions keep `__stdcall` (callbacks the
game passes as values); the convention of each function is in `names.tsv` (`watcall`, `cdecl`, `stdcall`, or `keep`
for a function whose prototype is not generated). A definition needs no `__cdecl` because it inherits the prototype.
`sprintf` of the game is the Watcom variadic convention even where the table says "cdecl".

A prototype with a parameter too many or too few breaks its callers **without any warning**: the registers and the
stack slots no longer line up. When in doubt, check the disassembly of the original.

Pseudocode from Ghidra is wrong about floats more than anything else (lost `atan2` arguments, x87 flags turned into
junk, order of sums); read the assembly for float code.

### `void` functions called through pointers (spec A10)

A function declared `void` in the table may be one whose EAX a caller uses. For a direct call the compiler cannot tell
you. For a call **through a pointer** (the menu `cb_draw` / `cb_key`, the `uibind` +0x18 callbacks, dialogs, network
vtables, showroom lights, volume sliders, the session vtable) the dispatcher uses the value. In the original the
function ends in a call to another function, and its EAX is the return of that last call. The fix is to return the
value of the final call and correct the signature in `names.tsv`. For example `heap_alloc_and_init` was `void` and
the game stopped with "Cannot allocate at least 26MiB". The list of dispatchers that use the value is in the history
document.

### Other convention details

- `stdcall` functions: the definition carries `__stdcall` and the row of `names.tsv` has convention `keep`. A
  function used as a value is declared before use (`(uintptr_t)name` needs the declaration; in `nfs4_data.c`, with as
  many `int` parameters as the `_name@N` decoration says).
- A function that takes a struct by value whose type is declared only inside one `segNNN.c` cannot have a generated
  prototype: its row has convention `keep` and an empty signature, and the real prototype is in the evidence.
- The `aistub_*` and `hook_stub_*` stubs are almost all `cdecl` and return the **last** argument.
- The private convention of the Modern Patch (hand-written assembly): `platform_ini_get_int` and `get_string` take
  EBP = the section. From C call them through `src/include/platform/plat_ini.h`.
- ABI differences between Windows x64 and System V were audited (spec R10a D20): the calls with mismatched types the
  compiler reports do not change meaning in either.

## 9. Conventions

- **Original address.** A recompiled function that corresponds to one of the original has a comment
  `/* 0xaddr */` on the line before its definition: the address in `nfs4.exe`. It is for readers (`names.tsv`, the
  Ghidra project, pseudocode); no tool reads it. Put it on any new function that corresponds to an original one.
  Every segment file includes `nfs4.h`.
- **Source of truth.** Hand-edited tables are applied by tools; the generated file is never edited:
  - `symbols/names.tsv` is the truth for names and signatures (it produces `nfs4_funcs.h`);
  - `symbols/types/*.tsv` for structs (it produces `nfs4_types.h`);
  - `symbols/static/datasyms.tsv` for the names of data (it produces `nfs4_data.h`);
  - `symbols/segnames.tsv` for the file names (`segnames.py apply`; `check` verifies).
  Evidence text goes into `/* */` comments in the generated header, and `merge_types.py` rewrites `*/` and `/*` inside
  it. Comments in headers must not contain `/*` (with `-we`, a nested comment is an error).
- **Line endings are LF.** `.gitattributes` has `* -text`, so there is no conversion. Python on Windows writes CRLF in
  text mode: open files with `open(..., newline='')` (or in binary mode) when a script edits a TSV, a header or a
  document. Do not write to a TSV with a script that re-sorts it.
- **Heredocs in Git Bash** lose `\0` and `\n` and collapse `\\` inside Python strings. Write the script to a file and
  run it with `python -I file.py`.
- **Encoding.** Read and write text as UTF-8.
- **Order of includes.** `nfs4.h` first; it includes `<nfs4_funcs.h>` with angle brackets so that a header generated in
  a build folder (with signature corrections) wins over the one in `src/include`.
- **Game code compile flags.** `-fshort-enums -fno-builtin-bcopy` plus the common ones of `CMakeLists.txt`
  (`-funsigned-char -fwrapv -fno-strict-aliasing`, ...). The game code is built at `-O2` in the product and at `-O0` in
  the x87 verification build.
- **No assembly.** Only `cc.h` may contain inline assembly (section 5).
- **Where a change goes.** The build is `bash tools/build.sh` (Git Bash on Windows; Linux uses the same script).
  Useful variants: `HEADLESS=1`, `X87=1 HEADLESS=1`, `GCC=1`, `LINUX=1`, `ARM64=1 LINUX=1`. The regression network is
  `python -I tools/headless_check.py [--build x87|gcc|linux|linux-gcc|linux-arm64]`. A change normally has to keep
  the product executable byte-identical (unless it is meant to change it) and the network green; a change to game code
  also needs the x87 run, a change to float behaviour the GCC run, a change to the platform, libc, types or headers the
  Linux run, a change to threads, float-to-integer conversion, signals or `cc.h` the ARM64 run, and a change to
  pointers or the data block `ptr64_scan.py check` with nothing pending. Run one `headless_check.py` at a time:
  each regenerates `nfs4_funcs.h`.
- **A new network script** is accepted only if it executes code that the others do not (measured by
  `tools/coverage.py`).
- **Local settings.** The folder of the game is not in the repository: copy `local.cfg.example` to `local.cfg` and set
  `game_dir`. The tools read it through `tools/localcfg.py`.

## 10. Known pitfalls

Condensed from the working notes. Items that refer to the original toolchain describe the original, or the build
until spec R08c (tag `ow-final`).

**Pointers and layout**

- A pointer slot read or written as an `int` through a raw macro compiles without warning and diverges on x86-64
  (section 4). A `memset` from `&obj->pointer_field` clears the pointer block. The address of a name that reads the
  mirror is the address of the mirror.
- Vectors of `int` that receive pointers (the sound zone in segment 360, the XA state, the `iov[3]` of segment 309, the
  `ctx` and `key` of the session) and file buffers with pointers (track, sound bank, engine tables, `.fce`, cardb) are
  sources of 32-bit assumptions: check sizes and strides when you touch them.
- Fixed i686 sizes appear in the original: the `memcpy` of `Car` (0xad4), the cardb record (0x3bc), list and render
  nodes allocated with 0xc/0x1c/0xe0, `qsort` with an element of 4, the 0xf1c-byte block of `g_lang`. Use `PSIZE`.
- C structs with pointers that are accessed by offset (`node[1]` in list predicates) or laid over the block need
  an audit: they are a common source of x86-64 divergence.
- `rbody_*` also operates on objects that are not `Car` (helicopter, props, `dynprop`): only the functions that read
  fields exclusive to `Car` take `Car *`.

**Libc and platform**

- `%ld` in a format, a game function called by the name of a libc function, a new `long`: see section 6; the build
  checks the last two.
- On Linux the test and build folders configured for one system do not serve the other. A CMake folder is not
  switched to another toolchain: `build.sh` and `unit_build.sh` delete a folder whose cache points at another one. Use
  a folder of its own for a new build.
- In the SDL build, the 224 slots of the game's import table have no system functions, only the 32-bit RVA of the
  name, as in the file. Code that calls an `IAT_*` entry crashes. A `dinput.dll` in the game folder (an ASI loader) and
  SilentPatch do not load in the SDL build because the import of DINPUT is gone.
- The video driver is the built-in one and `[NFS4] ThrashDriver` is ignored; the same `nfs4.ini` is shared with the
  original, which uses `dgvoodoo`. In the headless build `ThrashDriver` applies (`null` or `builtin`).
- `fatal_error` in the normal (not headless) build can open a visible message box: segment 1 calls `MessageBoxA` by
  name (the `MSGBOX` macro), not through the import entry that the headless runtime replaces. Not fixed.
- The headless mouse: with no mouse device `dinput_poll_mouse` returns without writing its outputs (as the original).
  A new caller that uses locals must initialise them under `NFS4_HEADLESS`; writing the position inside
  `dinput_poll_mouse` makes the menus follow the mouse and the `select` of scripts fail.
- `SDL3.dll` is per build: each executable goes with its own.
- Tests that only work on Windows (`test_sdl_file.sh`, `test_sdl_ini.sh`) damage a CMake folder if run on Linux:
  delete the folder.

**Floats**

- Floats in the x87 build: see section 5 (`-O0`, `CC_F32`, `CC_ULT`, bit copies as integers).
- The x87 `fistp` rounds to nearest where the original has no truncating call; `(int)x` truncates.
- The Ghidra pseudocode loses `atan2` arguments and the order of sums: read the assembly.
- The text printed for floats differs from the original in exact ties and in `-0.00` (section 6).

**Threads**

- Races between threads show up under stress, not in the normal network: the default battery passes almost always even
  with a race in the code. A change to threads, I/O or critical sections must also pass
  `python -I tools/headless_check.py --stress N`. A failing run is investigated with the probe (the stream and AIO dump,
  the event ring of segment 168, and the per-tick invariant `probe: stream ... corrupt|stalled`). `stream_get` and
  `stream_cancelrequest` no longer match the original (spec A01). A game that aborts may exit with code 0, so the check
  also fails on a message box.
- `MEM_PUBLISH` / `MEM_CONSUME` for any lock-free hand-over (section 7).
- Two `headless_check.py` runs at the same time fail: each regenerates `nfs4_funcs.h` and rebuilds its build. Do not
  edit `build.sh` while a build is running either: bash reads the script as it goes.

**Defects of the original that are kept on purpose**

- Clicking Multiplayer crashes in the original with the patch package's `connect.mnu`: `netmenu_connection_screen_init`
  (0x47d700) disables the `racenet` button without a null check, and that menu has no such button. When recompiling
  segment 70, reproduce the bug (do not add a null check unless that is decided).
- `racesnd_update_player_announcer` (segment 17) passes a 7-dword record (`e[7]`) to `sound_play_queued_sound`
  (segment 162), which reads 8 dwords. In the original the 8th is stack garbage; in the recompiled code it is an
  out-of-bounds read (undefined behaviour, harmless today). Not fixed, because it would change the product.
- `ras_get_entry_names` tells RAS that the buffer has 0x19c0 bytes, but before 0x825de0 only 22 entries (0x1768 bytes)
  fit. It may be a bug of the original.
- The autopilot (spec A02) runs the AI plan on the player's car only with the AI racer flags (0x0b: with `flags & 4`
  `airace_scan_segments_ahead` loops forever), and on an AI block of its own (`aicop_update_car` reads +0x688 of the
  player as police state: leaving the plan state there causes `fatal_error` on arrival). After the finish the game
  plays the replay by itself. The collision record of the car (+0x1ac..+0x1c8) is zeroed at the end of
  `carupd_update_car`: whoever reads it in the entry hook sees zero.
- The original has an intermittent hang at start-up in a video mode switch when run with dgVoodoo and SilentPatch; it is
  a deadlock between two threads of those wrappers, not of this code, and only the original uses them.

**Layout of the original, useful for reading code**

- The game's objects are linked in alphabetical order of file name, and the strings of `.data` follow that order.
  Boundaries between `.obj` are a `ret` followed by 1 to 15 zero bytes; compiler padding is NOPs (`8d 40 00`,
  `8b c0`, `90`).
- The EA heap is `mem_alloc(tag, size, flags)`. The `main` of the game is named `game_main` in `names.tsv`
  (0x4f7de0).
- The `bcopy` of the game (0x548660) chooses the copy method by global flags (0x5c3958, 0x5c3950).
- `FID` (Ghidra's function identification) does not tell apart functions with identical code that differ only in the
  API called (`rmdir`, `chdir`, `unlink`): check the API in the body.
- The Ghidra `parseSignature` loses the `*` when the **return** type is a pointer to a struct (`Car *f()` becomes
  `Car`).
