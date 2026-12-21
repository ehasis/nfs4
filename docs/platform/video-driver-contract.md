# THRASH driver contract (driver side)

Derived from the original driver DLLs in the game's `drivers` folder (Modern Patch):
- **voodoo2a.dll** (Glide 3; decomp in `decomp/thrash/voodoo2a/`): main source.
- **softtria.dll** (software rasterizer): the exported decomp **does not contain** the exported functions (only 26 functions below 0x60010000, none of them a `_THRASH_*`). The excerpts cited were read by disassembly (capstone) straight from the DLL.
- **dx6a.dll** (Direct3D 6; decomp in `decomp/thrash/dx6a/`): used as a tie-breaker. It maps each THRASH state to a known `D3DRENDERSTATE`, and that confirmed several semantics.
- Game side (`decomp/nfs4/`), only to check what the game actually calls.

Table values quoted here were read from the DLLs (`.data`/`.rdata` sections), not from the decomp. "(uncertain)" marks inference.

---

## 0. Overview

- All exports are `__stdcall`, with decorated names `_THRASH_name@N`. N is the number of argument bytes; all arguments are dwords.
- **The game resolves 33 names** (`thrash_load_driver` 0x55a580): about, is, selectdisplay, init, restore, setvideomode, talloc, tupdate, treset, settexture, window, clearwindow, flushwindow, pageflip, sync, clip, setstate, lockwindow, unlockwindow, readrect, writerect, drawquad, drawquadmesh, drawtri, drawtrimesh, **drawtristrip@8, drawtrifan@8**, drawline, drawlinemesh, **drawlinestrip@8**, drawpoint, drawpointmesh, **drawpointstrip@8**.
  - It **does not resolve** `idle@0`, `drawtristrip@12`, `drawtrifan@12` or `drawlinestrip@12`. The three original drivers export all of them (37 names); a new driver may export them for completeness.
- Right after `LoadLibrary`, the game calls `setstate(0x1f, 0x68)` (THRASH version) and `about()`. If the signature at +0 is `"XFD3"` (0x33444658) or `"2FD3"` (0x33444632), it sets the "is 3Dfx" flag (`_DAT_005c39b4`).
- The game's initialization sequence:
  1. `thrash_init` 0x580620: `setstate(0x12, window?)`, `setstate(0x19, hwnd)`, `setstate(0x13, &callbacks)`, `init()`, `setstate(0x25, 0)`.
  2. `platform_init_thrash_driver` 0x5041c0: `selectdisplay(n)`, `setvideomode(1, 2, 1)`, …
  3. `screen_set_video_mode` 0x51a710: `setvideomode(mode, nbuf, z)` in a loop until it succeeds.
- **Coordinates:** vertices arrive already in screen coordinates, in pixels, with y pointing down. The driver only rasterizes.
  - The voodoo uses `grCoordinateSpace(GR_WINDOW_COORDS)` and `grCullMode(GR_CULL_DISABLE)` (0x60001f40), that is, it does the culling itself.

---

## 1. Vertex layout

The vertex is **0x20 bytes**, 8 dwords. It is exactly the D3D `D3DTLVERTEX` (FVF `0x1c4` = XYZRHW|DIFFUSE|SPECULAR|TEX1, which dx6a builds in setstate 0x2a=0, 0x60003e70).

| off | type | meaning | voodoo (0x60003e40 and all draw*) |
|---|---|---|---|
| +0x00 | float | x in screen pixels | `GR_PARAM_XY` at 0 |
| +0x04 | float | y in screen pixels (down) | |
| +0x08 | float | z in 0..1 (0 = near) | `GR_PARAM_Z` at 8, converted to **z·65536** (adds `0x08000000` to the float bits = +16 on the exponent) |
| +0x0C | float | **oow = 1/w** (rhw) | `GR_PARAM_Q` at 0xC, unchanged |
| +0x10 | dword | diffuse color **ARGB** (A in the high byte) | `GR_PARAM_PARGB` at 0x10 |
| +0x14 | dword | D3D specular: ignored by the voodoo. The game stores the clipping *outcode* here (byte +0x14, `thrashed_compute_vertex_outcodes` 0x534040). In dx6 it becomes the specular color, with SPECULARENABLE=0; alpha receives the per-vertex fog only in table mode 0x69. | copied, not declared in the `grVertexLayout` |
| +0x18 | float | normalized u (0..1 = whole texture) | `GR_PARAM_ST0`: s = u·oow·256 (adds `0x04000000` to the oow bits = ×256) |
| +0x1C | float | normalized v | t = v·oow·256 |

- The voodoo `grVertexLayout` (0x60001f40) disables W, FOG_EXT, A, RGB, ST1, ST2, Q0, Q1 and Q2 and enables XY@0, Z@8, Q@0xC, PARGB@0x10 and ST0@0x18.
- **Non-square textures:** since Glide uses 0..256 on the larger side, s,t×256 only covers the whole texture if it is square. The voodoo `about` advertises `texturesquare` (flag bit 1), so the game should only request square textures (uncertain; to be confirmed in `talloc`).
- **Perspective:** u,v are perspective-corrected through oow. Color is linearly interpolated in screen space on the Voodoo2 (plain Gouraud). In OpenGL the natural choice is `gl_Position = (ndc.xy·w, depth·w, w)` with w = 1/oow.
- **Variant with 2 UV sets** (dx6a only): `setstate(0x2a,1)` switches to a **0x28**-byte vertex (FVF 0x2c4, +0x20/+0x24 = u2,v2). The voodoo does not handle 0x2a (falls to the default and returns 0). The game does not use it.
- **Stride of the mesh/@12 variants:** `DAT_600144c8`, default **0x20**, changed by `setstate(0x1e, stride)` (FUN_60005290). The @8 variants use a **fixed stride of 0x20** (pointer += 8 floats).

### Mesh format and @12 vs @8 difference

- **Mesh / @12:** `(int n, void *vbase, int *idx)`.
  - `n` = number of **primitives** (not vertices).
  - `vbase` = start of the vertex array.
  - `idx` = `int32` index array; vertex k = `vbase + idx[k]*stride`.
  - Indices consumed per primitive: quadmesh 4, trimesh 3, linemesh 2, pointmesh 1. In a strip or fan, n primitives use n+2 indices (triangles) or n+1 (lines).
- **@8:** `(int n, VERT *v)`, with `n` = number of primitives and the vertices **contiguous**, 0x20 apart, with no indices.
  - tristrip@8: n triangles over n+2 vertices; trifan@8: n triangles over n+2 vertices; linestrip@8: n lines over n+1 vertices; pointstrip@8: n points.
  - The game calls `drawtrifan(nverts-2, &DAT_00680660)` (0x456c00, 0x457ef0).
  - According to the comment in `nullthrash.c`, the game pushes 3 arguments, but the `@8` pops 8 bytes and the caller fixes ESP with `lea`. This does not affect the driver.

---

## 2. Exports

Convention: "voodoo:" summarizes what voodoo2a does and "soft:" the relevant differences in softtria.

### about@0 → `THRASH_ABOUT *`
- **voodoo** (0x60001560; filled in by FUN_60001730):
  - Builds the static struct at 0x60017c18 only once: zeroes 0xd0 bytes and fills it. If Glide is not initialized, it loads glide3x, does a temporary `grGlideInit`, queries, and shuts down.
  - Then applies overrides from `VOODOO2_<field>`/`THRASH_<field>` environment variables (FUN_60005000; the field names come from there).
  - Always returns the same pointer. Full struct in §4.
- **soft** (0x60002330): signature `"STRI"`, version 0x68, flags |= 0x1f, textures 16..256, nfmt=9, formats 2/3/4/7, pal[4]=1, texram=0, +0x74 = **0x8000**, name "Software Tri Renderer". The mode table comes from DirectDraw enumeration (callback 0x60002420).
- **dx6:** `"6D3D"`, textures 8..256, nfmt=0xc, +0x7c=6.

### is@0 → `int` (priority score; 0 = unavailable)
- **voodoo** (0x60001bf0):
  - The `VOODOO2_IS` environment variable overrides everything.
  - Otherwise it loads glide3x and compares the version (`grGetString(GR_VERSION)`) with "3.01" and "3.10.9": returns **100** (version ≥ 3.01 and ≤ 3.10.9), **95** (newer) or 0. It also requires `grGet(GR_NUM_BOARDS) > 0`.
  - Unloads glide3x at the end.
- **soft** (0x60002f50): always returns **100** (0x64).
- New driver: return a number > 0, for example 100.

### selectdisplay@4 (int n) → 1
- **voodoo** (0x60001d60): `grSstSelect(n)` if it changed; always returns 1.

### init@0 → `int` (≠0 = ok)
- **voodoo** (0x60001d90):
  - Returns **0 if already initialized** (`DAT_60017b88`).
  - Builds a table of 256 floats 0..255 (0x60018140), creates an event, loads glide3x, calls `grGlideInit` and `grErrorSetCallback`.
  - `selectdisplay(env VOODOO2_DISPLAY|THRASH_DISPLAY|0)`, then FUN_60001730 (caps) and `setstate(0x2e, 1.0f)` (gamma).
  - Returns `grGet(GR_NUM_BOARDS)`, that is, the number of boards.

### restore@0 → 1
- **voodoo** (0x60001ea0): for each open display, `setvideomode(0,0,0)` (closes it); releases DirectDraw; `grGlideShutdown`; unloads glide3x; clears the error callback.

### setvideomode@12 (int mode, int nbuf, int zbuf) → `int` (1 = ok)
- `mode` = index into the mode table (**starting at 1**); `nbuf` = number of color buffers (2 = double, 3 = triple); `zbuf` ≠ 0 requests a depth buffer. `nbuf == 0` only closes the current window.
- **voodoo** (0x60002230 → FUN_60001f40):
  - Gets the HWND through the `+4` callback of the `setstate(0x13)` struct, if present, and calls `SetForegroundWindow`.
  - On the Voodoo Rush (subtype 1), outside the window thread, it does the switch by message 0x465 to the window thread.
  - If `zbuf` and `mode.maxbufz < nbuf`, it turns z off.
  - Calls `grSstWinOpen(hwnd, res[mode], 0, GR_COLORFORMAT_ARGB, GR_ORIGIN_UPPER_LEFT, nbuf, zbuf?1:0)`. The `res` table (0x60014400) maps mode index to `GrScreenResolution_t`.
  - On success: width/height via `grGet(GR_VIEWPORT)`, `treset()`, `grTexCombine` (texture = texel), `grEnable(GR_ALLOW_MIPMAP_DITHER)`, vertex layout, `grCullMode(DISABLE)` and `grGet(GR_FOG_TABLE_ENTRIES)`.
  - Finally **FUN_60005470: applies the default states** (§3.3) and returns 1.
- The game requests `nbuf = 2 + extra`, limited by `mode+0x14`, and `zbuf = (nbuf <= mode+0x18)` (0x51a710).

### talloc@20 (int w, int h, int fmt, int palfmt, int nmips) → handle (0 = failure)
- `w`,`h` in texels (power of 2; the voodoo truncates with log2 via the float exponent). `fmt` = texture format code (§4.3). `palfmt` = palette format (the game passes 4 or 0; it comes from `thrash_pick_texture_format` 0x55b180). `nmips` = number of mipmap levels **beyond** the base.
- **voodoo** (0x60002390):
  - largeLod = log2(max(w,h)); aspect = log2(w) − log2(h), clamped to ±3 (8:1); smallLod = max(0, largeLod − nmips).
  - `grTexCalcMemRequired`, linear allocation in the TMU without crossing a 2 MB boundary. Returns **0 if out of memory**.
  - Ignores `palfmt`.
  - The handle is a pointer to a 0x24-byte struct: GrTexInfo {smallLod, largeLod, aspect, glideFmt, data} + TMU address + evenOdd=3 + next + pointer to the texture's own palette.
- **dx6** (0x60005880): stores w,h,fmt,palfmt; mipmaps = `(nmips & 0xffff)+1` levels; `nmips>>16` = texture stage (0x10000 → stage 1). On the first failure, it keeps failing until the next `treset`.
- **soft** (0x60003c90): no mipmaps; stores 8 bits (fmt 2, plus the palette area), 16 bits (3/4/7) or 32 bits.
- The game **never dereferences** the handle. -1 is used as "invalid cache" and 0 as failure.

### tupdate@12 (handle, void *pixels, uint32 *pal) → handle (0 = failure in dx6)
- **voodoo** (0x600024d0):
  - If `pixels`: `grTexDownloadMipMap` with **all levels contiguous, from largest to smallest**, with no row padding (each level is w·h·bpp bytes). If `pal` also comes in, copies **256 dwords** to the texture's own palette, loaded in `settexture`.
  - If `pixels == 0` and `pal != 0`: loads `pal` as the **global palette** immediately (`grTexDownloadTable`).
- **dx6** (0x600059f0 → 0x6000a9c0): the palette becomes RGB PALETTEENTRY and alpha is discarded. The mip chain is read contiguously: offset += pitch·h per level (0x6000ab10).
- **soft** (0x60003e00):
  - With 16 bits and a 565 destination, it copies directly; otherwise it converts. Detects whether a 1555 texture has transparent pixels (marks 3 or 4).
  - Format 2 with `pixels==0` updates only the palette.

### treset@0 → 1
- **voodoo** (0x60002560): frees all textures, returns the allocation pointer to `grTexMinAddress` and increments the `setstate(0x37)` counter, notifying callback 0x27.
- **dx6:** does flush and sync, releases the surfaces.
- The game calls it up to 9 times, until it receives ≠0 (`render_reset_textures` 0x469100).

### settexture@4 (handle) → int
- `0` = no texture.
- **voodoo** (0x600025b0):
  - `grTexSource` on TMU0 (and TMU1); loads the own palette, if any.
  - When going from "no texture" to "with texture" (or the reverse), redoes the combine (FUN_60002660, §3.2 state 6).
  - Calls callback 0x27 with `(1, handle)`.
- `setstate(1, h)` is equivalent to `settexture(h)`.

### window@4 (int n) → int
- Chooses the buffer that is drawn to and locked.
- **voodoo** (0x600026e0): `n==0` becomes 1; `grRenderBuffer(n-1)`, that is, **1 = front**, **2 = back**; returns 1.
- **soft** (0x600033f0): surface table [0]=null?, [1]=primary, [2]=back in memory; returns 0 if the surface is null.
- **dx6:** 0 → none (returns 0); 1 front, 2 back; 3/5 = another surface.
- The game draws with window(2) and sometimes uses (1) and (0) to clear all of them (`thrashed_clear_all_pages` 0x534510).

### clearwindow@0
- **voodoo** (0x60002710): `grBufferClear(color = state 3, alpha 0, depth = 0xffff)`.
  - Clears the current buffer inside the **clip rectangle**.
  - Depth is only cleared if z-write is on. That is why the game does `setstate(4,mode)` before and `setstate(4,0)` after (`thrashed_clear_window` 0x5344e0).

### flushwindow@0
- **voodoo:** does nothing.
- **dx6:** flushes the triangle batch and calls EndScene.

### pageflip@0
- **voodoo** (0x60002740): waits for `grGet(GR_PENDING_BUFFERSWAPS) <= MAXPENDING` (state 0x6d) and calls `grBufferSwap(interval = state 0x67, default 1 = vsync)`.
- After the swap, the back buffer contents are undefined. The game clears every frame.

### idle@0
- Does nothing (voodoo and soft). The game does not resolve it.

### sync@4 (int mode) → int
- **voodoo** (0x600027a0):
  - 0 = `grFinish` (waits for the GPU), returns 0;
  - 1 = returns `GR_IS_BUSY`;
  - 2 = waits for the retrace (via `GR_VIDEO_POSITION`), returns 0;
  - 3 = free FIFO space.
- **dx6:** lock+unlock (forces the wait).
- The game only uses `sync(0)`.

### clip@16 (x0, y0, x1, y1) → 1
- Rectangle with **exclusive** x1/y1. The game passes `(x, y, x+w, y+h)` (0x51a120).
- **voodoo** (0x60002880): `grClipWindow` directly.
- **soft** (0x60003490): clamps x0,y0 ≥ 0 and x1,y1 ≤ width/height.
- The clip applies to everything: triangles, lines, points and clearwindow.

### setstate@8 (uint state, int value) → int (1 = accepted, 0 = unsupported or invalid value)
- Full table in §3.

### lockwindow@0 → `THRASH_LOCK *` (NULL = failure)
### unlockwindow@4 (THRASH_LOCK *) → int
### readrect@20 / writerect@20
- Details in §5.

### drawquad@16 (v0, v1, v2, v3)
- **voodoo** (0x60003a20; order confirmed in the assembly 0x60003bb0–0x60003be5):
  - Tests culling **only on (v0,v1,v2)**.
  - If it passes, draws triangles **(v0,v1,v2)** and **(v2,v3,v0)**, with no further test.
  - Uses the "no cull" triangle pointer `DAT_6001812c`, which can be swapped for the AA or trilinear one (§3, states 9/0xb).

### drawquadmesh@12 (n, vbase, idx)
- **voodoo** (0x60003c00): n quads, 4 indices each; same logic as drawquad.

### drawtri@12 (v0, v1, v2)
- **voodoo** (0x60003e40): culling test (§3, state 2) and then `grDrawTriangle` (pointer `DAT_60018134`).

### drawtrimesh@12 (n, vbase, idx)
- **voodoo** (0x60003fa0): n triangles, 3 indices each, with culling on each.

### drawtristrip@12 (n, vbase, idx)
- **voodoo** (0x60004150): n triangles over n+2 indices: (i0,i1,i2), (i1,i3,i2), (i2,i3,i4), (i3,i5,i4)…
- The order alternates to keep orientation; culling on each triangle.

### drawtristrip@8 (n, v)
- **voodoo** (0x60004d70): same as @12, with contiguous vertices; calls `drawtri` on each triangle.

### drawtrifan@12 (n, vbase, idx)
- **voodoo** (0x600046c0): (i0,i1,i2), (i0,i2,i3), …; n triangles.

### drawtrifan@8 (n, v)
- **voodoo** (0x60004dd0): (v0,v1,v2), (v0,v2,v3), …; n triangles, via `drawtri`.

### drawline@8 (v0, v1)
- **voodoo** (0x60004920 → 0x60003650):
  - The line becomes a **quad** of thickness `LINEWIDTH` (state 0x10; half-width at 0x60014060, default 0.5), offset perpendicular to the major axis and with **+0.5** on all coordinates (constant 0x60011670).
  - Draws 2 triangles without culling. The attributes (color, uv, z) come from the vertices.
- **soft:** Bresenham (0x60005150).

### drawlinemesh@12 (n, vbase, idx)
- **voodoo** (0x600049f0): n lines, 2 indices each.
- Game usage: 0x4d2f10, 0x4de520, `0x4ec690(count/2, buf+1, buf+0x2001)`.

### drawlinestrip@12 (n, vbase, idx)
- **voodoo** (0x60004af0): n lines over n+1 indices.

### drawlinestrip@8 (n, v)
- **voodoo** (0x60004e10): n lines over n+1 contiguous vertices.

### drawpoint@4 (v)
- **voodoo** (0x60004c70): `grDrawPoint` (1 pixel).

### drawpointmesh@12 (n, vbase, idx)
- **voodoo** (0x60004ce0): n points, 1 index each.

### drawpointstrip@8 (n, v)
- **voodoo** (0x60004e40): n contiguous points.

---

## 3. `setstate`: full table

Flow in the voodoo (0x60002950):
- main `switch`; anything not handled falls to **FUN_60005290** (default).
- Accepted states, on both paths, call the **state 0x27 callback** (`DAT_60017d2c(state, value)`) at the end. Refused states (return 0) do not call it.
- The value is a dword; in some states it is a float passed by its bits.

dx6a (0x60003e70) splits the high word of the state off as the **texture stage** (`0x10029` = state 0x29 on stage 1) and has extensions 0x190–0x19b. Equivalences: `RS` = `D3DRENDERSTATE_*` and `TSS` = texture stage state.

### 3.1 States the game uses

Derived from `decomp/nfs4` and `src/`.

| state | name (ini) | values | voodoo (Glide) | dx6 (D3D) | suggested OpenGL |
|---|---|---|---|---|---|
| 1 | (texture) | handle / 0 | `settexture` | `settexture` | bind / no texture |
| 2 | CULL | 0 = none; 1 = discard area<0; 2 = discard area≥0 | software culling: `DAT_60017d38` = 1 / 0x80000000 / 0. The triangle is drawn if `signbit(cross) != DAT`, with `cross = (x1-x0)(y2-y0) - (x2-x0)(y1-y0)`. With y down, area>0 = clockwise on screen. Invalid value → 0. | `RS_CULLMODE` 1/3(CCW)/2(CW) | same software culling (a cross of +0.0 passes in mode 1) |
| 3 | BACKGROUNDCOLOUR | 0x00RRGGBB (the game passes 0 or 0xff000000) | stored for `clearwindow` | viewport clear RGB | `glClear` color |
| 4 | DEPTHBUFFER | 0 = off; 1 = Z-buffer; 2 = **W-buffer** | 0: `grDepthBufferFunction(ALWAYS)`, `grDepthMask(0)`, without touching the mode. 1/2: `grDepthBufferMode(ZBUFFER/WBUFFER)` + func = state 0x28 + mask 1. Other value → 0. | `RS_ZENABLE` 0/1/2(USEW), ZWRITE, ZFUNC; W unavailable → Z and returns 0 | test+write; in mode 2 depth comes from oow (see §6) |
| 6 | SHADE | 0 = no vertex color; ≠0 = Gouraud; 3 = special | FUN_60002660, detailed below | `RS_SHADEMODE` FLAT/GOURAUD; with 0, dx6 forces diffuse to 0xffffffff (0x60007dd0) | 0 → constant white color |
| 7 | FILTER | 0 = point; 1 = bilinear; 2 = anisotropic | `grTexFilterMode(tmu, v, v)` (0 POINT, 1 BILINEAR) | TSS MAG/MIN 1/2, 5/3 | NEAREST/LINEAR |
| 10 | TRANSPARENCY | 0, 1 = chroma key, 2 | 0: chroma off + `grAlphaTestFunction(ALWAYS)`. 1: `grChromakeyMode(ENABLE)` + alpha `GREATER`. 2: chroma off + alpha `GREATER` (the reference stays at the one from state 0x24). Other value → 0. | 0: `ALPHABLENDENABLE=0`; 2: =1; 1 → **0** | see note "blend vs alpha test" |
| 0xd | TEXTURECLAMP | 0 = clamp; 1 = wrap; 2 = mirror | `grTexClampMode` 1/0/2; 2 only with the TEXMIRROR extension, otherwise 0 | TSS ADDRESS 3/1/2 | CLAMP_TO_EDGE / REPEAT / MIRRORED_REPEAT |
| 0xe | FOGDENSITY | integer n < 0x1000 → density = **1/n**; otherwise float bits | recomputes the 64-entry table from the curve of state 0x15 and calls `grFogTable` (resampled if the hardware has >64 entries, FUN_600028b0) | `RS_FOGTABLEDENSITY` | density uniform |
| 0xf | FOGCOLOUR | 0x00RRGGBB | `grFogColorValue` | `RS_FOGCOLOR` (&0xffffff) | uniform |
| 0x12 | (window?) | ≠0 = windowed mode (uncertain) | DirectDraw `SetCooperativeLevel` flags: 0x11 − (v≠0) | same | can be ignored |
| 0x13 | (callbacks) | pointer to a struct of 8 pointers (below) | stores +4 (gets HWND), +8 (registers message handler), +0x14 (lock callback), +0x18 (message/error); NULL zeroes everything | copies 8 dwords | keep the lock and message ones |
| 0x15 | FOGMODE | 0 = fog off; 1 = fog on; 2 = linear curve; 4 = exp; 8 = exp² | 0/1: `grFogMode(DISABLE / WITH_TABLE_ON_Q)`. 2/4/8: only selects the curve (applied on the next 0xe). Other value → 0. | 0/1: `RS_FOGENABLE`; 2/4/8: `RS_FOGTABLEMODE` LINEAR/EXP/EXP2 | on/off + type |
| 0x19 | (hwnd) | HWND | stores it and uses it in `grSstWinOpen` | `SetCooperativeLevel` | the game window's HWND |
| 0x1f | (THRASH version) | 0x68..0x6a | stores it at +8 of about (out of range → 0x6a) | same | store |
| 0x25 | (query timer) | — | **0** (default) | **0** | **return 0** (otherwise the game registers a timer, 0x580620) |
| 0x2e / 0x65 | (gamma) | float (bits), 1.0 = neutral | writes `SST_[RGB]GAMMA`/`SSTV2_*` to the environment and calls `guGammaCorrectionRGB(g,g,g)` if the window is open | gamma ramp (clamped to 0..4) | gamma in the final blit (shader) |
| 0x68 (=0x38) | ALPHA | 0..3 | see §3.2 | see §3.2 | `glBlendFunc` |
| 0x6a (=0x39) | (z write) | 0/1 | `grDepthMask` | `RS_ZWRITEENABLE` | `glDepthMask` |
| 0x2bd, 0x2bf, 0x2c2 | (software only) | — | **0** (not handled) | **0** | **return 0** (details below) |

### 3.2 Details

**SHADE (6) × texture.** Voodoo combine (FUN_60002660). "local" is the vertex color (iterated) or, with SHADE=0, the constant color (never configured; dx6 uses white, so treat it as white).

| | no texture | with texture |
|---|---|---|
| SHADE 0/1/2 | rgb = local, a = local.a | rgb = tex·local, a = tex.a·local.a |
| SHADE 3 | same | rgb = tex·local + local.a (additive highlight), a = tex.a |

In dx6 the default is COLOROP = MODULATE (tex, diffuse) and ALPHAOP = MODULATE, or SELECTARG1 = tex.a if the card cannot modulate alpha. The game only uses 0 and 1.

**ALPHA (0x38 / 0x68): blend.** The voodoo calls `grAlphaBlendFunction(src, dst, ONE, ZERO)`; the destination alpha does not matter.

| value | voodoo | dx6 | equation |
|---|---|---|---|
| 0 | SRC_ALPHA, ONE_MINUS_SRC_ALPHA | SRCALPHA, INVSRCALPHA | normal translucent |
| 1 | SRC_ALPHA, ONE | SRCALPHA, ONE | additive |
| 2 | ZERO, ONE_MINUS_SRC_ALPHA | ZERO, INVSRCALPHA | darken |
| 3 | DST_COLOR, ZERO | DESTCOLOR, ZERO | multiply |

Other value → 0. The game toggles 0x68 = 0/1 per polygon (`render_run_tri_list_two_pass` 0x46c310).

**Note "blend vs alpha test" (state 10).** Glide has no "blend enable": on the voodoo the blend of state 0x68 is **always active**, and state 10 only touches chroma key and alpha test. In dx6, state 10 turns `ALPHABLENDENABLE` on and off, and alpha test is always on (0x6a50: `ALPHATESTENABLE=1`, `ALPHAFUNC=GREATER`, ref 0; then state 0x24 sets the reference). Since the defaults and the game use 10 = 2, in both drivers the effect is: **blend on + alpha test (alpha > 0x10)**. Suggestion: blend always on according to 0x68 and alpha test according to 10/0x24, discarding if `a <= ref` (GREATER) or `a < ref` (GEQUAL). With 10 = 0, voodoo and dx6 diverge; the game never does that.

**ALPHATEST (0x24).**
- voodoo: 0 → `ALWAYS`; v ≠ 0 → `grAlphaTestFunction(GEQUAL)` + `grAlphaTestReferenceValue(v)`.
- dx6: 0 → off; v ≠ 0 → GREATER, ref = v.
- Default 0x10. Value in 0..255.

**Fog (0x15, 0xe, 0xf, 0x69).**
- The voodoo fog is **table-based, indexed by w** (`GR_FOG_WITH_TABLE_ON_Q`, with w = 1/oow of the vertex): 64 entries at the positions `w_i = guFogTableIndexToW(i) = 2^(3+(i>>2)) / (8-(i&3))` (FUN_60001500), with interpolation between them. The entry is 0..255 and is the fog fraction (final color = lerp(color, fogcolor, f/255)).
- Curves (generated in 0xe), with w_max = w_63 ≈ 52429:
  - **linear (2):** f = clamp(w/65536) (FUN_60001470(…, 0, 65536)). Ignores density, and there is no start/end on the voodoo.
  - **exp (4, the game's):** f = (1 − e^(−d·w)) / (1 − e^(−d·w_max)) (FUN_60003290).
  - **exp² (8):** f = (1 − e^(−(d·w)²)) / (1 − e^(−(d·w_max)²)) (FUN_60003350).
- dx6 also accepts **0x16/0x17** (FOGSTART/FOGEND, integers converted to float), used in linear mode; on the voodoo they fall to the default and return 0.
- Game usage: `setstate(0x15,4)` (exp) when the video mode changes, then `0x15 = 1/0` per batch. The density comes from `fog_set_amount` 0x4bfb30: `0xe = (100 − %) · 5`, that is, n from 5 to 500, density 1/n.
- In OpenGL: f = 1 − exp(−w/n) per fragment, with w = 1/oow interpolated with perspective correction. The normalization divisor is ≈1 in this range.
- **0x69:** user fog table (pointer to 64 bytes in the Glide table format). voodoo: `grFogTable` (resampled). dx6: resamples to 256 entries and passes to per-vertex fog in the specular alpha (0x600057b0; the index could not be confirmed, and in dx6 it seems to be by z). The game does not use it.

**MIPMAP (0xb).**
- 0 = no mip; 1 = nearest; 2 = nearest with dither; 3 = trilinear.
- voodoo: `grTexMipMapMode(tmu, v, lodBlend = (v==3))`; with 1 TMU and v=3, swaps the triangle drawing for **two-pass trilinear** (FUN_600038c0/FUN_60003950: two passes with `grTexCombine` and additive blend).
- dx6: MIPFILTER NONE/POINT/LINEAR; v=2 → 0.

**Others that fall into the voodoo main switch:**

| state | voodoo | dx6 | comment |
|---|---|---|---|
| 5 DITHER | 0 → off; 1 → 4x4; 2 → 2x2 (`grDitherMode(v^3)`) | `RS_DITHERENABLE` | ignorable in GL |
| 8 (LOD bias) | `grTexLodBiasValue(tmu, float)` | `RS_MIPMAPLODBIAS` | float by bits; default 0 |
| 9 (antialias) | `grEnable/Disable(GR_AA_ORDERED)` + AA triangles (`grAADrawTriangle`, 0x600039e0/0x60003a00) | `RS_ANTIALIAS` | ignorable |
| 0xc CHROMACOLOUR | `grChromakeyValue(ARGB)` | accepted with no effect (returns 0) | only with 10=1 |
| 0x10 LINEWIDTH | half-width = v·0.5 (float) | — | default 1 |
| 0x18 / 0x66 DEPTHBIAS | `grDepthBiasLevel(v)` (16-bit z units) | z += v/32768 | different scales between drivers; the game only uses the default 0 |
| 0x28 (ZFUNC) | `grDepthBufferFunction(v)` (0 NEVER, 1 LESS, 2 EQUAL, **3 LEQUAL** (default), 4 GREATER, 5 NOTEQUAL, 6 GEQUAL, 7 ALWAYS); other → 0 | `RS_ZFUNC` v+1 | same numbering as Glide |
| 0x2c DEFAULTPALETTE | `grTexDownloadTable(PALETTE, pal)` (global palette of 256 dwords) | same (per texture) | default: VGA palette at 0x600144cc |
| 0x67 | `grBufferSwap` interval (default 1) | — | vsync |
| 0x6b | Voodoo1/2 only: enables DirectDraw creation | — | ignore |
| 0x6c | Voodoo1/2 only: 0 → `grEnable(GR_PASSTHRU)`, otherwise disable | — | ignore |
| 0x6d MAXPENDING | max pending swaps before pageflip | — | default max(nbuf−2, 0) |
| 0x6e | writes `*(HMODULE*)v` = glide3x; v NULL → 0 | — | ignore (return 0) |
| 0x6f | number of TMUs; 0 only queries | — | ignore |

**Voodoo default (FUN_60005290).** Returns 1 and calls callback 0x27 in the cases below; any other state returns **0** without a callback. dx6 has an identical default (FUN_600070b0).

| state | effect |
|---|---|
| 2 | CULL (same as the dx6 switch; on the voodoo 2 only exists here) |
| 0x12 | `DAT_60017d28` (window mode) |
| 0x13 | callbacks struct (below) |
| 0x19 | HWND |
| 0x1a | message/error callback (+0x18 of the struct) |
| 0x1b | message handler registrar (+8) |
| 0x1c | lock callback (+0x14) |
| 0x1e | **vertex stride** of the mesh/@12 (default 0x20) |
| 0x1f | THRASH version (0x68..0x6a) |
| 0x20 / 0x21 | driver **malloc / free** (used in talloc, lockwindow etc.) |
| 0x27 | **state-change callback** `void cb(state, value)`, called after every accepted setstate and by `settexture(1, h)`. The game does not set it. |
| 0x37 | texture generation counter (`treset` does `setstate(0x37, n+1)`, only to notify the callback) |

**`setstate(0x13)` struct** (game: `PTR_plat_call_timer_dispatch_005c8e58`):

| +0 | +4 | +8 | +0xc | +0x10 | +0x14 | +0x18 | +0x1c |
|---|---|---|---|---|---|---|---|
| timer_dispatch | win_get_hwnd | win_msg_handler_set(msg, fn) | win_msg_handler_find | plat_com_set_interface | **plat_lock_toggle(int)** (critical section) | **plat_output_message(mode, msg)** (0 fatal, 2 printf, 3 debug) | plat_call_mode2_handler |

The voodoo calls `lock_toggle(1)`/`(0)` around **every framebuffer access**: lockwindow/unlockwindow, readrect and writerect. A new driver should do the same, because the game uses this to synchronize with the window thread.

**States the voodoo refuses (returns 0), accepted by others:**

| state | where accepted | meaning |
|---|---|---|
| 0x11 FLATFANS | — | |
| 0x16 / 0x17 | dx6 | linear fog start/end |
| 0x23 | dx6 | ? |
| 0x26 | dx6 | query: writes `*v` |
| 0x29 | dx6 | texture stage combine: values 0,1,3–7,0x62,0x63 → COLOROP/ARG |
| 0x2a | dx6 | vertex format with 1 or 2 UVs |
| 0x2b BACKBUFFERTYPE | — | |
| 0x2f STENCILBUFFER | dx6 | |
| 0x30 / 0x34 / 0x35 / 0x36 | dx6 | stencil function/operations |
| 0x3a DISPLAYMODE | — | |
| 0x190–0x19b | dx6 | specific extensions |

The dx6 defaults call 0x2a, 0x29, 0x10029, 0x2b, 0x11 and 0x2f, but the game uses none of them.

**States only in softtria** (setstate 0x600030c0). The hardware drivers return 0; the game only calls them when the driver is the software one (`DAT_008287c0 & 1`, `DAT_005b2b94 == 1`):

| state | effect |
|---|---|
| 0x1d | destination surface descriptor {ptr, pitch, fmt (3/0xb → 555, 4 → 565), w, h} |
| 0x2bd | the game's shading span function pointer (`render_shade_span_16bpp`, 0x469840) |
| 0x2be | mode, with a jump table 0..7 |
| 0x2bf | stored value (`thrashed_submit_quad` 0x5360a0 uses 0/1/2/4) |
| 0x2c0 / 0x2c1 | store and return 0 |
| 0x2c2 | flag turned on around drawquad/drawtri (0x46a370, 0x46bfd0) |

What softtria does **not** support: state 4 (returns 0: no z-buffer), 8, 9, 0xd and 0x38 (return 0). States 7, 0xb, 0xe, 0xf and 0x15 are accepted and ignored (the code only returns 1). Its blend goes only through 0x68.

### 3.3 Default states applied in `setvideomode`

FUN_60005470 (voodoo) and 0x60007290 (dx6) apply the same list. The value can be overridden by an environment variable `<DRIVER>_<NAME>` or `THRASH_<NAME>` (FUN_60004f90).

```
setstate(1,0)  2 CULL=1  7 FILTER=1  6 SHADE=1  10 TRANSPARENCY=2  0x24 ALPHATEST=0x10
0xb MIPMAP=1  3 BACKGROUNDCOLOUR=0  0xc CHROMACOLOUR=0  5 DITHER=1 (dx6: 0)  0x15 FOGMODE=0
0xe FOGDENSITY=0  0xf FOGCOLOUR=0xffffffff  0x38 ALPHA=0  0xd TEXTURECLAMP=0  0x2e=1.0f
0x18 DEPTHBIAS=0  8=0  4 DEPTHBUFFER=(zbuf?2:0)  0x6d MAXPENDING=max(nbuf-2,0)  0x2a=0
0x29=0  0x10029=0  0x2b=1  0x11 FLATFANS=1  0x10 LINEWIDTH=1  0x2c DEFAULTPALETTE=<VGA>
0x2f STENCILBUFFER=0   (dx6: + 0x3a DISPLAYMODE)
```

Note: **CULL=1** and **DEPTHBUFFER=2 (W-buffer)** are the defaults.

---

## 4. `about` struct and tables

### 4.1 `THRASH_ABOUT` (0xd0 bytes)

The names come from the environment variables of FUN_60005000.

| off | name | voodoo | soft | dx6 | game usage |
|---|---|---|---|---|---|
| +0x00 | signature | `"2FD3"` (0x33444632) | `"STRI"` | `"6D3D"` | `XFD3`/`2FD3` → "3Dfx" flag |
| +0x04 | (size) | 0xd0 | 0xd0 | 0xd0 | |
| +0x08 | version | state 0x1f (0x68 in the game; default 0x6a) | 0x68 | same | |
| +0x0C | flags | 0x4f, plus 0x80 if 1 TMU | ‑ \| 0x1f | 0x21 \| … | bits below |
| +0x10 | texturewidthmin | 1 | 0x10 | 8 | the game uses max(+0x10, +0x1c) |
| +0x14 | texturewidthmax | 0x100 | 0x100 | 0x100 | and min(+0x14, +0x20) |
| +0x18 | texturewidthmultiple | 1 | 1 | 1 | |
| +0x1C | textureheightmin | 1 | 0x10 | 8 | |
| +0x20 | textureheightmax | 0x100 | 0x100 | 0x100 | |
| +0x24 | textureheightmultiple | 1 | 1 | 1 | |
| +0x28 | clipalign | 1 | 0 | 0 | |
| +0x2C | number of texture formats (last index) | 0xb | 9 | 0xc | |
| +0x30 | `int *fmtcaps` | 0x60014068 | 0x6003f004 | | indexed up to 0xb without checking |
| +0x34 | number of palette formats (last index) | 4 | 4 | 4 | |
| +0x38 | `int *palcaps` | 0x6001409c | 0x6003f030 | | entry [4] |
| +0x3C | number of modes | 0x10 | dynamic | | |
| +0x40 | `MODE *modes` | 0x600140b8 (entry 0 empty, **indices 1 to n**) | | | |
| +0x44 | numstages | 0 | — | number of stages | **the null driver puts the name here (wrong, but harmless)** |
| +0x4C | name (up to +0x6b) | "3Dfx Voodoo2" | "Software Tri Renderer" | "DX6 3rash…" | |
| +0x6C | subtype | 0 Voodoo Graphics, 1 Rush, 2 Voodoo2, 3 Banshee, 4 Voodoo3 | 0 | | Rush → `setvideomode` via message |
| +0x70 | textureramsize | TMU memory (`grTexMaxAddress − grTexMinAddress`, aligned to 16) | 0 | | <2 MB → warning; ≤4 MB → 128 car textures |
| +0x74 | textureramtype | 1 (separate TMU), 3 (UMA) | **0x8000** | | `(&0xf)==1` and bit **0x8000** (byte +0x75 & 0x80) enable 256 and 8888 car textures (0x508b90, 0x532920) |
| +0x78 | author (char*) | "AUTHOR: Frank Barchard …" | | "Daniel Kennett" | |
| +0x7C | dxversion | 5 | | 6 | |
| +0x80 | hardware string | copied if version > 0x69 | | | |

**Flags +0x0C** (FUN_60005000): bit0 linewidth, bit1 texturesquare, bit2 texturewidthpowerof2, bit3 textureheightpowerof2, bit4 software, bit5 windowed, bit6 globalclut, bit7 trilinear2pass.

### 4.2 Mode table (stride 0x28)

| off | field |
|---|---|
| +0x00 | width |
| +0x04 | height |
| +0x08 | bpp (16) |
| +0x0C | pixel format code (= `lockwindow`; voodoo = **4**, 565). The null driver puts 0. |
| +0x10 | flags: bit0 = usable mode; the game requires bit0=1 and **bit1=0** (`screen_find_video_mode` 0x51a530; bit1 is uncertain) |
| +0x14 | maximum number of color buffers **without** z (0..3) |
| +0x18 | maximum number of color buffers **with** z (0..3) |
| +0x1C..+0x24 | 0 |

- Voodoo modes (0x600140b8, indices 1..16):
  - 1 = 640×480 (3/2), 2 = 800×600 (2/1), 3 = 960×720 (1/1), 4 = 1024×768, 5 = 1280×1024 and 6 = 1600×1200 have flags=1. The buffers are recomputed in `about` with `grQueryResolutions` (FUN_60001b60) and capped at 3.
  - 7..16 (320×200 … 856×480) have flags=0 and buffers 0.
- The game accepts only 4:3 modes (w·3 == h·4) of 15/16 bpp, or 32 bpp with the flag, and with `+0x14 ≥ 2+extra`; otherwise it raises a fatal error. See `screen_enum_video_modes` 0x51a390.

### 4.3 Texture formats and caps

Caps bits: **bit0 = supported**; **bit2 (4) = no usable alpha**. The game skips the format when it needs alpha (`thrash_caps_flag4` 0x55b170). The other bits are not used.

| code | format | Glide (fmtmap 0x60014464) | caps voodoo / soft / null | source |
|---|---|---|---|---|
| 0 | — | 0 | 0/0/0 | |
| 1 | paletted (4 bits?) (uncertain) | — | 0/0/0 | "with palette" font source candidate in the game |
| 2 | **P8**: 8-bit palette index | `GR_TEXFMT_P_8` (5) | 1/1/0 | |
| 3 | **ARGB 1555** | `ARGB_1555` (0xb) | 1/1/1 | dx6: masks 0x7c00/0x3e0/0x1f |
| 4 | **RGB 565** | `RGB_565` (0xa) | 1/1/1 | dx6: 0xf800/0x7e0/0x1f |
| 5 | RGB 888 (24 bits) | — | 0/0/0 | dx6 |
| 6 | **ARGB 8888** (32 bits) | — | 0/0/1 | dx6 (masks 0xff0000…); the game uses it on 256 car textures |
| 7 | **ARGB 4444** | `ARGB_4444` (0xc) | 1/1/1 | dx6: 0xf00/0xf0/0xf/0xf000 |
| 8 | **AI44**: alpha in the high nibble, intensity in the low | `ALPHA_INTENSITY_44` (4) | 1/0/0 | 1st font candidate (`thrash_pick_vram_font_format`: 8, 7, 1+pal, 2+pal, 6) |
| 9 | **AP88**: high byte = alpha, low byte = palette index | `AP_88` (0xe) | 1/0/0 | |
| 0xa | ? | 0 | 0 | |
| 0xb | **X555** (15 bits, no alpha) | 0 | 0 | `lockwindow` code in dx6; the game treats 3/0xb together |
| 0xc | dx6 only: data with an 8-byte header (compressed?) (uncertain) | — | | |

- **Palettes:** `palcaps[4]` is 5 on the voodoo (supported, but without alpha: `GR_TEXTABLE_PALETTE`, RGB) or 1 if glide has the `PALETTE6666` extension (palette with alpha). On soft it is 1.
- The palette has **256 dwords 0xAARRGGBB**; alpha is only used with 6666.
- The `palfmt` = 4 of `talloc` is this format.
- `mrc_pick_texture_format` 0x4edba0 requires format 3 or 7 for the cars.

---

## 5. Framebuffer: lockwindow / unlockwindow / readrect / writerect / clearwindow / window / clip

**Struct returned by `lockwindow`** (the game reads +0..+0x10, in `screen_init_surface_from_window` 0x574140 and `thrash_lock_window_surface` 0x5807e0):

| off | field |
|---|---|
| +0x00 | `void *pixels` (pointer to pixel (0,0) of the current window) |
| +0x04 | `int pitch` in bytes. **May be greater than w·bpp** (Glide returns the LFB stride, typically 2048) |
| +0x08 | format code: **2** = 8 bpp, **3/0xb** = 15 bpp, **4** = 16 bpp 565, **5** = 24, **6** = 32; any other value is treated as 16 |
| +0x0C | width |
| +0x10 | height |
| +0x14 | (voodoo) locked buffer |
| +0x18 | (voodoo) flags: 1 = read lock, 2 = write lock |

- **voodoo** `lockwindow` (0x60003420):
  - `grFinish`, then `lock_toggle(1)`.
  - `grLfbLock(READ_ONLY, current_buf, ANY, UPPER_LEFT, FXFALSE)` and `grLfbLock(WRITE_ONLY, …)`. The pointer used is the read one, or the write one on the Voodoo2.
  - `pixel pipeline = FALSE`: the write is raw, with no blend, z or clip.
  - The format is **always 4 (565)**; w/h come from `GR_VIEWPORT`. The struct is allocated with the driver's malloc.
  - On failure: `lock_toggle(0)` and NULL.
- The locked buffer is the one selected by `window` (1 = front, 2 = back). The pointer is for **reading and writing**: the game draws 2D directly into it (menus, videos).
- **unlockwindow** (0x60003540): undoes the locks, frees the struct, `lock_toggle(0)`; returns the result of `grLfbUnlock` (1 = ok). NULL → returns 1.
- **readrect@20 (x, y, w, h, void *dst) → int** (0x600035a0):
  - `grLfbReadRegion(current_buf, x, y, w, h, stride = w*2, dst)`, inside `lock_toggle`.
  - 16-bit 565 pixels, packed rows. Returns FXBool (1 = ok).
  - The game reads 2×2 from the **back buffer before the pageflip** for the lens flare intensity (`render_sample_screen_pixel` 0x46ca20) and interprets it by the mode's bpp (0x10 = 565, 0xf = 555, 0x20 = 8888).
  - The null driver returns 0 on purpose (no flare).
  - dx6: via lockwindow, with 4 bytes per pixel if fmt==5, otherwise 2.
- **writerect@20 (x, y, w, h, const void *src) → int** (0x600035f0): `grLfbWriteRegion(current_buf, x, y, GR_LFB_SRC_FMT_565, w, h, FXFALSE, stride = w*2, src)`.
- **clearwindow**, **window** and **clip**: see §2. The clear respects the clip; depth is only cleared with z-write on; the clear value is 0xffff (far).
- **soft:**
  - `lockwindow` (0x60003530) of the back buffer returns a static in-memory surface {ptr, pitch, 3 = 555 or 4 = 565, w, h}.
  - For the front, it locks the DirectDraw primary surface and adjusts the pointer to the origin of the client area. With 32 bpp it returns **5**, which is inconsistent with the game, which reads 5 as 24 bpp; the same applies to dx6.
  - `unlockwindow` only unlocks the primary.

---

## 6. Open points and what to confirm at run time

1. **Depth in W-buffer (state 4 = 2, the default).**
   - In Glide, with `WBUFFER` depth comes from **oow (q, +0x0C)**, not z (+0x08). See also 0x28 = LEQUAL and clear 0xffff.
   - Check whether the z the game writes is coherent (dx6 without W uses z). For OpenGL, decide between `gl_FragDepth` from w (for example, log/linear normalized) and the vertex z.
   - Record the range of z and oow in a race frame.
2. **Pixel center.**
   - D3D6 puts the pixel center at integer coordinates; OpenGL at +0.5. Glide is uncertain: the voodoo line adds +0.5 (0x60003712), which suggests a .5 center on the Voodoo.
   - Compare the HUD and fonts visually with and without a 0.5 offset.
3. **"Constant" color with SHADE=0:** the voodoo never calls `grConstantColorValue`; dx6 uses white. Assume white (to be confirmed).
4. **Non-square textures:** with `texturesquare` advertised, does the game request only square textures? Record w/h in `talloc`. If a rectangular one shows up, the voodoo's ×256 only covers the whole texture on the larger side; in GL, use normalized u,v.
5. **Formats 1, 0xa and 0xc** and the exact meaning of caps bit 2. What the game actually requests depends on the advertised caps: record the (fmt, palfmt, nmips) tuples in `talloc`. Recommendation: advertise the same ones as the voodoo (2, 3, 4, 7, 8, 9), plus 6 if you want 8888 car textures.
6. **Mode flag bit1** (+0x10 & 2): the game rejects modes with it set; the meaning is unknown.
7. **window(0):** the voodoo treats it as 1 (front); dx6 returns 0 (none); the null driver uses the back one. The game calls `window(0)` after locking and to clear pages. Check whether anything draws with window 0.
8. **Drawing and locking on the front buffer (window 1):** in GL with double buffering, this requires emulating the front (for example, with separate FBOs for front and back and presentation on pageflip). Confirm when the game uses window(1) to draw or lock.
9. **0x12:** exact semantics (windowed vs full screen) inferred only from `SetCooperativeLevel`.
10. **setstate return for unknown states:** the hardware drivers return **0** (including for 0x25, 0x2bd, 0x2bf and 0x2c2). The null driver returns 1 for everything except 0x25. It is better to imitate the hardware.
11. **Per-vertex fog (+0x14, specular alpha)** only exists in dx6 with the 0x69 table. The game writes outcodes at +0x14, so the driver must **ignore +0x14**.
12. **drawtrifan:** the game's caller pushes more arguments than the @8 pops (comment in the null driver). Export `__stdcall` with 8 bytes, as in the originals.

### Corrections to `src/headless/nullthrash.c` and to the "Null THRASH driver" notes
- `about+0x44` is **numstages**, not the name. The name is at **+0x4C**. This is harmless, because the game does not read the name.
- `mode+0x0C` should be **4** (format code, as on the voodoo). The null driver puts 0, and the game does not seem to read it.
- `about+0x74`: bit **0x8000** (the voodoo does not set it; softtria does) and `(&0xf)==1` control the 256 and 8888 car textures. The comment in the null driver is right.
- `window(0)`: on the voodoo it is the front buffer (the null driver uses the back one).
- `setstate`: imitate the hardware and return 0 for unknown states (0x2bd, 0x2bf, 0x2c2 etc.), besides 0x25.
- The rest of the null driver's contract checks out: mode table indexed from 1, `lockwindow` {pixels, pitch, fmt, w, h} with 2 = 8, 3/0xb = 15, 4 = 16, 5 = 24, 6 = 32 bpp, handles ≠0, caps with 12 entries.
