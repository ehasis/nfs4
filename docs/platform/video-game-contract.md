# THRASH contract, game side

A survey of what `nfs4.exe` (Modern Patch) actually asks of the THRASH driver, written to build a new driver
(SDL3 + OpenGL). The source is the recompiled code in `src/game/segNNN.c`. Where the game only passes a number, the
meaning of the state came from the decompiled `dx6a.dll` driver (`decomp/thrash/dx6a/functions/`), and it is
marked **(dx6a)**. Anything inferred is marked **(uncertain)**.

Cross references: `src/headless/nullthrash.c` (the null driver, which already runs the game) and the project notes
(sections "Headless mode" and "Item 2").

---

## 0. Overview

### 0.1 Loading and resolving the exports

> **SDL build (R04):** the SDL3 driver is compiled into the exe. seg134 decides and writes `Type=d3d`/`FogSupport=1`
> without reading `thrash.ini`; seg316 resolves the same 33 names through the `sdlv_thrash_proc` table, via the
> platform (`sdly_thrash_*`). A DLL is only used with `[SDL] ThrashDll=<name>` (in the SDL headless build, with
> `ThrashDriver`). The contract below holds for both forms. Project notes, "Video driver built into the SDL build
> (R04)".

- `platform_load_thrash_ini` (seg134.c:511) reads `drivers\<name>\thrash.ini`: `[THRASH] File` (the DLL), `Type`
  (`d`→8, `v`→4, `s`→1; seg134.c:539), `FogSupport`, `DirectDrawLagFix`, `[ENV]`.
- `g_render_flags` (0x8287c0) = Type. The bit index (`DAT_008287bc`) selects the initialization path in
  `platform_init_thrash_driver` (seg134.c:111): 0 = software, 2 = voodoo, 3 = Direct3D.
- **The new driver must declare `Type=d3d`** (like the null driver and dx6/dx7/dx8). Everything else in this
  document describes the `g_render_flags == 8` path. The `&1` (software) and `&4` (voodoo) paths appear only as notes.
- `platform_check_directx_and_load_driver` (seg134.c:62) does `LoadLibrary`+`FreeLibrary` on the DLL once before the
  real load, and requires DirectDraw level 5 (the system `ddraw.dll`), unrelated to the driver. **`DllMain` must not
  do heavy work.**
- `thrash_load_driver` (seg316.c:30) resolves **33** decorated names (`__stdcall`), read from the exe's .data:

| name | args (bytes) | used? |
|---|---|---|
| `_THRASH_about@0` | – | yes, a lot |
| `_THRASH_init@0` / `_THRASH_restore@0` | – | yes |
| `_THRASH_selectdisplay@4` | 1 | yes (once) |
| `_THRASH_setvideomode@12` | 3 | yes |
| `_THRASH_talloc@20` / `_THRASH_tupdate@12` / `_THRASH_treset@0` | 5 / 3 / 0 | yes |
| `_THRASH_settexture@4` | 1 | yes (fonts) |
| `_THRASH_setstate@8` | 2 | yes, a lot |
| `_THRASH_window@4`, `_THRASH_clearwindow@0`, `_THRASH_flushwindow@0`, `_THRASH_pageflip@0`, `_THRASH_sync@4` | | yes |
| `_THRASH_clip@16` | 4 | yes |
| `_THRASH_lockwindow@0` / `_THRASH_unlockwindow@4` | 0 / 1 | yes (startup, videos, debug) |
| `_THRASH_readrect@20` | 5 | yes (lens flare, screenshot) |
| `_THRASH_drawquad@16`, `_THRASH_drawquadmesh@12`, `_THRASH_drawtri@12`, `_THRASH_drawtrifan@8`, `_THRASH_drawline@8`, `_THRASH_drawlinemesh@12` | | yes |
| `_THRASH_drawtrimesh@12` | 3 | only in `clip_draw_tri_mesh` (seg043.c:281), which **has no callers** |
| `_THRASH_is@0`, `_THRASH_writerect@20`, `_THRASH_drawpoint@4`, `_THRASH_drawpointstrip@8`, `_THRASH_drawpointmesh@12`, `_THRASH_drawlinestrip@8`, `_THRASH_drawtristrip@8` | | **never called** (they only appear in the seg316 table and in the seg429 slots) |

- `_THRASH_idle@0` is **not** resolved by the game. The 7 never-called exports can be stubs, but they must exist:
  the game only tests `setstate` and `about` against NULL (seg316.c:48-50).
- Before `about`, the loader already calls **`setstate(0x1f, 0x68)`** (seg316.c:49). In dx6a, 0x1f is the requested
  API version, clamped to 0x68..0x6a. Then comes `about()`: if `*(int*)about` is `'XFD3'` or `'2FD3'`, it sets
  `g_thrash_is_fx`, which is never read. Any signature works.
- If the environment variable `THRASH_DRIVERNAME` exists, it replaces the DLL name, unless the name starts with `!`
  (seg316.c:77). If `LoadLibrary` fails, there is a second attempt with the suffix `a` (`"%sa"`).

### 0.2 Usage map by phase

- **Race (per frame)**: `window(2)`, `flushwindow`, `pageflip`, `clearwindow`, `setstate` (dozens),
  `drawquad`/`drawtri`/`drawtrifan`/`drawline` (3D), `drawquad`/`drawquadmesh`/`drawtri`/`drawline`/`drawlinemesh`
  (HUD, text, minimap), `clip`, 2×2 `readrect` every 8 frames (lens flare), `tupdate` (dashboard when the camera
  changes), `about` (cheap, called during texture conversions).
- **Menus (per frame)**: `window(2)`+`clearwindow` (`thrashed_begin_frame`, seg173.c:1068), 2D quads,
  `drawquadmesh` (text), `flushwindow`+`pageflip` (`thrashed_end_frame`, seg173.c:1077), 3D car in the showroom, and
  `tupdate` every frame in the video wall (seg180).
- **Transitions**: `treset`, bulk `talloc`/`tupdate`, `setvideomode` (on every race entry and exit), loading
  screens.
- **Rare**: `lockwindow` (startup, `.mad` videos, debug car dump), `readrect` of window 1 (screenshot), `sync`,
  `selectdisplay`, `restore`.

---

## 1. Per export

Convention: all are `__stdcall` and are called through the `p_THRASH_*` pointers. Return types come from how the
game uses the value.

### about() → pointer to the capabilities struct

Callers: seg316.c:51 (signature), seg134.c:194 (`platform_init_thrash_driver`: +0x70/+0x74), seg134.c:227
(`platform_warn_low_texture_ram`: +0x70), seg150.c:73/366/390/419 (modes), seg520.c:13
(`thrash_find_display_mode`), seg172.c:969/1182 (textures), seg125.c:399 (`mrc_pick_texture_format`), seg137.c:452
(`cardraw_init_session`), seg320.c:52/71 (fonts).

Use: called often, including for every converted texture. It must **always return the same pointer, stable and
cheap**. The fields are in section 5.

### init() → int

Only in `thrash_init` (seg518.c:158), right after `setstate(0x12, arg)`, `setstate(0x19, hwnd)` and
`setstate(0x13, &callbacks)`. Return 0 = failure: `win_shutdown` and then fatal ("glide env failed", seg134.c:173).
In dx6a the returned value is the number of monitors. Once per run.

### restore() → int (ignored)

- `platform_shutdown` (seg134.c:450);
- `thrash_shutdown_ex` (seg518.c:129), called by exit handlers (`thrash_shutdown`, `screen_shutdown_display`).

**It can be called twice**, and `setstate(0x25, 0)` comes after the first one (seg518.c:127). It must be
idempotent.

### selectdisplay(n) → ignored

`platform_init_thrash_driver` (seg134.c:175), with n = `DAT_008287a0`: the number after the `@` in
`ThrashDriver=name@N`, default 0. It is called **after** `init` and after a first `setvideomode`. In dx6a, if the
driver is already active, `selectdisplay` calls `restore` and picks the monitor (uncertain: the new driver must
accept `setvideomode` again right afterwards).

### setvideomode(mode, nbuffers, zbuffer) → int

| caller | args | context |
|---|---|---|
| `screen_set_display_mode` (seg430.c:81) | `(m, 2, 1)`, with m = `thrash_find_display_mode(640,480,16,2,1)` or 1 if not found | startup, right after `init` |
| `platform_init_thrash_driver` (seg134.c:176) | `(1, 2, 1)` | startup, after `selectdisplay` |
| `screen_set_video_mode` (seg150.c:445-447) | `(sel, bufs, hi)`: `bufs = min(g_buffers+2, mode[sel].+0x14)` (`g_buffers` = 0, so 2); `hi = mode[sel].+0x18 >= bufs` | entry (`main_load_game_resources`, seg129.c:146) and exit (`main_unload_game_resources`, seg129.c:215) of **every race**; always returns to mode 1 in the menus |

- Return 0 = failure. `screen_set_video_mode` retries up to 10 times and then goes fatal (seg150.c:445-452).
- `mode` is a **1-based index** into the `about` table.
- `zbuffer`: 1 = 16-bit Z; in dx6a, 2 = 32-bit. The game only passes 0 or 1.
- Around the switch (seg150.c:437-467), the game does `flushwindow`, `pageflip`, `window(2)`,
  `setstate(3,0xff000000)`, then `clearwindow`+`pageflip` twice; switches the mode; `setstate(4,hi)`,
  `setstate(0x15,4)`, `window(2)`, clears and flips twice again; finally `setstate(0x2e, gamma)`.
- If `sel == g_mode_cur`, it only copies the mode entry, without calling the driver (seg150.c:425).

### talloc(w, h, fmt, palfmt, mip) → handle

Called directly or through `render_talloc` (seg059.c:88, `__stdcall`, forwards the 5 args):

| caller | args | when |
|---|---|---|
| `texture_create_texture_from_image` (seg172.c:1196/1202) | `(w,h,fmt,4,0)` if fmt==2, else `(w,h,fmt,0,0)` | loading FSH textures (track, sfx, slides) |
| `texture_load_paletted_texture` (seg172.c:1339/1346) | `(p,p,7,0,0)` or `(p,p,2,4,0)` | **software only** (seg172.c:1416-1419) |
| `thrashed_create_texture_from_image` (seg173.c:323) | `(w,h,fmt,0,0)` | menus, cursors |
| `thrashed_load_image_into_atlas` (seg173.c:508) | `(size,size,fmt,0,0)`, size ∈ {32,64,128,256} | tiled menu images |
| `thrashed_create_blank_texture` (seg173.c:310) | – | no callers |
| `mrc_alloc_texture` (seg125.c:418) | `(w,h,3 or 7,0,0)` | car textures |
| `mad_init_frame_buffers` (seg119.c:90) | `(64,64,4,0,0)` | video, **voodoo only** (see §6) |
| `vidwall_upload_image_tiles` (seg180.c:254) | `(32,32,fmt,0,0)` | menu video wall |
| `thfont_create_texture` (seg320.c:218) | `(s,s,fontfmt,palfmt,0)`, s = power of 2 between 32 and 256 | fonts |
| `dash_load` (seg109.c:84) | `(w,h,2,4,0)` | **software only** |

- **The 5th argument is always 0**: no mipmaps (in dx6a it is the number of extra mip levels).
- The 4th is the palette format: 4 for paletted formats, or whatever `thrash_pick_texture_format` finds for fonts
  (4 or 0).
- The handle is stored back as an `int`. The game **never dereferences it**. 0 = failure (the game stores 0 and
  carries on without a texture); -1 is the "unknown" value of the state cache (seg059.c:113). In dx6a, values
  < 0x10 are special (0 disables the texture; 1 and 2 disable stages). **Recommendation: handles ≥ 0x10, never 0 or
  -1** (uncertain whether ≥ 0x10 is needed).
- **There is no export to free a texture**: textures accumulate until the next `treset`. The car showroom allocates
  256×256 for every car selected (seg097.c:1213). The driver must not fail from lack of memory: after a failure,
  dx6a refuses every `talloc` until the next `treset`.

### tupdate(handle, pixels, palette) → ignored

Loads or reloads the whole image. The callers are the same as for `talloc`, plus:
- `thrashed_update_texture_from_image` (seg173.c:264), used by seg075 every menu frame;
- `dash_update_texture` (seg109.c:212/216): **reload during the race**, when the camera enters or leaves the
  dashboard view;
- video wall (seg180.c:212/256): several 32×32 textures **per frame** in the menu;
- voodoo video (seg119.c).

`palette` = NULL, except in formats 1 and 2 (256-dword ARGB palette; seg172.c:1199, seg320.c:200). The layout is in
§4.

### treset() → int

`render_reset_textures` (seg059.c:96): retries up to 9 times, until the return is non-zero. Invalidates all
handles; afterwards the game recreates what it needs. Called in:
- `thrashed_clear_cursor_textures` (seg173.c:116), which comes from `thrashed_init` (seg173.c:1232), from
  `game_enter_frontend_mode` (seg103.c:483) and from `seg103.c:506`;
- `loadscr_show_slide` (seg118.c:158 and 175: **before and after** the loading slide);
- videos (seg119.c:80/140).

### settexture(handle) → ignored

- `thrash_bind_texture` (seg320.c:227): every font, before the text `drawquadmesh`;
- `mad_present_due_frame` (seg119.c:191): voodoo only.

Equivalent to `setstate(1, handle)`; in dx6a, case 1 of `setstate` calls `settexture`. **Note**: fonts switch the
texture without going through the `render_setstate` cache. That is why `font_flush_queued_text` invalidates the
cache (seg170.c:146). The driver does not need to do anything special.

### setstate(state, value) → int

See §2. The return value matters in a few cases:
- `setstate(0x15, 4)` non-zero ⇒ the driver has fog (`g_render_ready`, `DAT_008287d8`; seg134.c:186-193);
- `setstate(0x25, 0)` non-zero ⇒ the game registers a timer callback that calls `setstate(0x25,0)` on every tick
  (seg518.c:162-163). dx6a and the null driver return 0;
- the probe (seg134.c:83) stores a mask in `DAT_008287c4` that nobody reads.

### clip(x0, y0, x1, y1) → ignored

Only in `screen_set_clip_rect` (seg150.c:325), with `(cx, cy, cx+cw, cy+ch)`: **x1/y1 exclusive**, clamped to the
screen. Called on every view change (main view, mirror, split screen), in the HUD, in menus (credits) and at the end
of every frame (`render_call_window_helper` → full screen, seg059.c:1085).

In dx6a, `clip` **only defines the `clearwindow` rectangle** (`_THRASH_clip@16` stores the rectangle and
`clearwindow` clears only that). Drawing is not clipped by the driver: the game clips the geometry itself (§3.4).

### window(n) → ignored

| n | where | purpose |
|---|---|---|
| 2 | before every frame (`render_present_frame` seg059.c:1190/1196, `thrashed_begin_frame`, `render_sync_window`, `screen_set_video_mode`, seg154.c:308, `loadscr_draw_progress_bar` seg118.c:232) | back buffer (drawing target) |
| 1 | `screen_lock_window(…,1)` (d3d video, debug dump), screenshot (seg153.c:52), `main_unload_game_resources` (seg129.c:224), `thrashed_clear_all_pages` (seg173.c:144) | front buffer (what is on screen) |
| 0 | after every `unlockwindow` (seg431.c:50, seg431.c:123), `main_unload_game_resources` (seg129.c:226), `thrashed_clear_all_pages` | "no window" |

In dx6a, `window` only chooses the surface that `lockwindow` locks (0 = none). Drawing and `clearwindow` always go
to the back buffer. See §6.

### clearwindow()

- Every frame start: `render_present_frame` (seg059.c:1198) and `thrashed_begin_frame` → `thrashed_clear_window`
  (seg173.c:126), which **turns state 4 on during the clear** (`setstate(4, g_render_mode)`, clear,
  `setstate(4, 0)`);
- mode switch, race unload, slides (seg118.c:164-172), videos, shutdown (seg129.c:523).

Semantics in dx6a (dx6a seg 0x600096a0): clears **only the `clip` rectangle** with the color of state 3, and clears
Z **only if state 4 is on**.

### flushwindow()

Ends the scene and submits the batch. Comes before every `pageflip`, except in `render_present_frame(0,0)` and in
`mad_present_due_frame`. Also comes before the lens flare `readrect` (seg059.c:1192-1193).

### pageflip()

Presents the frame. Race: `render_present_frame` (seg059.c:1195) at the **start** of the next frame, and
`render_flush_and_flip` (seg059.c:1269) when paused. Menus: `thrashed_end_frame` (seg173.c:1080). Also in the
clear-and-flip sequences and in slides. See §6 on buffer persistence.

### sync(0) → ignored

`render_sync_window` (seg059.c:1260: `window(2)` follows; used when the race is paused and in netsetup, seg154.c:295),
`loadscr_draw_progress_bar` (seg118.c:231 and 268) and `mad_free_frame_buffers` (seg119.c:136). In dx6a it is
lock+unlock, i.e. it waits for the GPU. Always with argument 0.

### lockwindow() → `{void *pixels; int pitch; int fmt; int w; int h}*`

See §6. Callers:
- `screen_init_surface_from_window` (seg431.c:86): at startup, windows 1 and 2, only to read the pointer, pitch,
  format and size; unlocks immediately;
- `screen_lock_window` (seg431.c:20): through `gfx_set_surface(&g_vidwnd_static_a)` → window 1;
- `thrash_lock_window_surface` (seg519.c:28): no callers.

NULL = failure. The game tests this in `screen_lock_window` and `screen_init_surface_from_window`.

### unlockwindow(desc) → ignored

Receives the pointer returned by `lockwindow` (seg431.c:45, 122; seg519.c:69).

### readrect(x, y, w, h, buf) → int

| caller | args | context |
|---|---|---|
| `render_sample_screen_pixel` (seg059.c:1151/1161/1175) | `(sx, sy, 2, 2, buf)`, window 2, **after `flushwindow` and before `pageflip`** | sun lens flare: the RGB average of the 4 pixels goes to `g_render_sampled_pixel_rgb`. Enabled with the flare option (`g_cfg_7c3d64`), one frame in 8 (seg059.c:1108). Return 0 = no sample (no flare) |
| `sim_save_screenshot_tga` (seg153.c:53) | `(0, 0, g_surf_w, g_surf_h, pixels)`, after `window(1)` | screenshot key in the race (`Desktop\NfsHS_NN.tga`) |

The pixel format follows the mode's bpp (`DAT_008539ac`, a copy of `mode.+8`):
- 16: 565;
- 15: 555;
- 32: 8888 (bytes B, G, R, X).

Rows come packed (`w*Bpp` bytes per row), top to bottom (dx6a layout 0x60003ae0).

### drawquad(v0, v1, v2, v3)

Four pointers to 0x20-byte vertices (§3). Callers:
- 3D: `clip_draw_quad` (seg043.c:343, after `DEPTH_FIX`), `clip_draw_quad_checked` (seg043.c:567) and
  `cmd_draw_quad_bc` (seg059.c:765);
- direct HUD, unclipped: seg107.c:992/1048 (starting lights), seg108.c:161, seg110 (speedometer, tachometer,
  panels, banners, buttons), seg119.c:194 (voodoo video).

The software ones (`thrashed_submit_quad`, seg173.c:662; seg180.c:312) do not count. Race and menus.

### drawquadmesh(nquads, verts, idx)

- `idx`: `int32`, 4 per quad, indexing `verts` with a stride of 0x20;
- all text goes through here (`thrash_draw_quadmesh_scaled`, seg320.c:236: `idx` = `g_sfont_index_table`,
  identity 0..399);
- HUD: seg107.c:1078/1093 (n=2, idx `{0,1,2,3, 1,4,5,2}`), seg110.c:156 etc. (n=2/3/4/8);
- screen borders: `screen_draw_border_quads` (seg150.c:151/153, n=2 or 4; idx at 0x5bf128 =
  `{0,1,9,8, 2,3,11,10, 1,2,5,4, 6,7,10,9}`).

`clip_draw_quad_mesh` (seg043.c:527) has no active caller.

### drawtri(v0, v1, v2)

3D (`clip_draw_tri` seg043.c:332, `clip_draw_quad` split into 2 triangles, `cmd_draw_tri_bc` seg059.c:706,
`draw_tri_z` seg059.c:837, `clip_tri_checked_to_tris` seg043.c:1159) and the HUD needles (seg110.c:436/443).

### drawtrifan(ntris, verts, junk)

- seg043.c:848 (`clip_tri_to_fan`);
- seg043.c:956/965 (`clip_poly_with_state`, which is only called from the software handler
  `render_cmd_draw_tri_list_a`).

The game pushes **3** arguments, but the export is `@8`: the driver reads `(int ntris, vertex *verts)` and pops 8
bytes. The caller restores ESP with `lea` (project notes, seg043). `ntris = nverts - 2`, with contiguous 0x20-byte
vertices in `g_fan_out` (0x680660). `ntris <= 0` can arrive (when clipping leaves fewer than 3 vertices, `cnt-2`):
**the driver must ignore `ntris <= 0`** (dx6a does `if (0 < n)`). Used in the race whenever a triangle crosses the
screen edge or the near plane.

### drawline(v0, v1)

`clip_draw_line` (seg043.c:205/274: menu lines `thrashed_draw_line`, draw-list line commands, HUD lines in
seg110.c:1999-2055) and the tachometer (seg110.c:623). The color is per vertex and interpolated (gradient in
`thrashed_draw_line`). 1-pixel width.

### drawlinemesh(nlines, verts, idx)

`idx` in `int32` pairs:
- minimap: `vbuf_flush_lines` (seg123.c:164, identity idx) and seg111.c:860 (grid, identity idx at 0x5bc794);
- HUD: seg110.c:275 (panel corners; idx `{0,1, 1,2, 2,3, 3,0}`).

Always untextured (`setstate(1,0)` before).

---

## 2. setstate: everything the game passes

The game calls the driver through `render_setstate` (seg059.c:128, which caches states 1, 4, 0xd, 0xe, 0xf, 0x15,
0x68 and 0x6a), through local `T_SETSTATE` macros and through type-5 draw-list commands (`render_cmd_setstate`,
seg059.c:1039). The 0x6a cache **only forwards the value while the cached state 4 is greater than 0**
(seg059.c:174-181 and 512-521).

The meanings come from dx6a's `_THRASH_setstate@8` (decomp/thrash/dx6a/functions/0x60003e70.c and 0x600070b0.c).
In them, `FUN_60009410(rs, v)` is D3D6 `SetRenderState` and `FUN_600093c0(stage, tss, v)` is `SetTextureStageState`.

| state | values the game passes | from where | meaning (dx6a) |
|---|---|---|---|
| **1** | texture handle, or 0 | per poly (`cache_tex` seg059.c:69; `TEX_HANDLE(c[6])`), HUD (`g_tex_ui`, 0), menus (`TL_TEX(tile)`), cursor (seg059.c:1309, seg173.c:1210), particles (seg082.c:135), sky, minimap, showroom car (seg037.c:516/546/576) etc. | `settexture(v)`; 0 = no texture (vertex color only) |
| **2** | 0 (always, in d3d paths); 1 in voodoo video (seg119.c:81) | `render_set_states_default_*`, `render_init_states`, `thrashed_init` (seg173.c:1245), seg134.c:185 | culling **in the driver** by the sign of the 2D area: 0 = none, 1 = CCW, 2 = CW. In practice the game **does not use culling** |
| **3** | `0xff000000` (seg150.c:440/461), `0` (seg103.c:482, seg129.c:221/522, seg134.c:125), `0xff000000\|rgb` of the track sky (`render_set_background_color` seg059.c:1220; seg106.c:903) | | `clearwindow` color (ARGB; dx6a uses only the RGB) |
| **4** | 0, 1 = `g_render_mode` (mode Z × user option); `hi` (0/1) on mode switch (seg150.c:456); 2 only in the probe (seg134.c:83) | `render_init_states` seg059.c:225, `thrashed_clear_window`, sky (type-5 commands in seg106.c:679-707: 4=0 at the start, 4=`g_render_mode` at the end), showroom (seg037.c:799-819), car lights (seg097.c:922), borders (seg150.c:149/154) | Z test **and write**: 0 = off (ZFUNC=ALWAYS, ZWRITE=0); 1 = on (ZWRITE=1, ZFUNC=LESSEQUAL); 2 = W-buffer. **In dx6a, changing state 4 also rewrites ZWRITE**, and the game's cache depends on that (uncertain: see §8) |
| **6** | 1 (d3d: seg134.c:184); 0/1 in several places **only with `g_render_flags & 1`** | | shading mode: 0 = flat, and dx6a then **forces the vertex color to 0xffffffff**; 1 = Gouraud. In the d3d path it is always 1 |
| **7** | 0 and 1 in `thrashed_draw_image_tinted` (seg173.c:689/712: turns the filter off for images with more than 10 tiles and back on); 1 in voodoo video | | texture filter: 0 = point, 1 = bilinear, 2 = anisotropic. **The default must be bilinear**, because the game never turns it on explicitly in the d3d path |
| **10 (0xa)** | 2 | seg134.c:178 (once) | ALPHABLENDENABLE=1 (0 turns it off). **Alpha blending is always on** |
| **0xd** | 0/1 per poly (bit 0x40 of the command; `cache_0d` seg059.c:76), 0 in the `default_*`, 0/1 around sfx loads (seg172.c:1389-1404), 1 at the start of the race load (seg129.c:144), 0 in voodoo video | | addressing: 0 = CLAMP, 1 = WRAP, 2 = MIRROR. In dx6a it is global state applied at draw time, and the calls around loads have no effect on textures (uncertain: in a Glide driver it might have been per texture) |
| **0xe** | `5*(100-pct)` with pct from the sky keyframe, clamped to 1..100 (5..500); `5*(100-pct)*scale` (`fog_set_amount_scaled`, seg100.c:57; scale = `round((1-a)*b*0.01)`, seg106.c:1447); 0 in `fog_reset` (seg100.c:86) and in `fog_set_amount(0)` | `sky_draw` (seg106.c:1454/1471/1477), only with `g_render_ready` | fog density: v=0 → 0; `0 < v <= 0xfff` → density = 1/v (float); **v > 0xfff → the int is read as float bits** (dx6a). With scale > 8, a scaled value goes past 0xfff (uncertain: see §8) |
| **0xf** | ARGB color from the sky keyframe | `fog_set_color` (seg100.c:31) | fog color (RGB) |
| **0x12** | `arg` = `(g_config & 1) == 0` = **0** (`g_config` = 1 in `platform_init`) | `thrash_init` seg518.c:155, before `init` | "window": 0 = exclusive fullscreen; non-zero = windowed mode (dx6a adds the window position in `lockwindow` and uses Blt on flip) |
| **0x13** | pointer to the table of 8 game callbacks at 0x5c8e58 | seg518.c:157, before `init` | see below |
| **0x15** | 4 (probe and mode switch: seg134.c:151/186, seg150.c:459); 0/1 per poly (`g_render_ready` = fog option; bit 0x8 of the command forces 0; seg059.c:504-511); 0 in several places (seg037.c:750/802…, seg097.c:801, seg106.c:576) | | 4 = **EXP** table-fog mode (8 = EXP2, 2 = LINEAR); 0 = FOGENABLE=0; 1 = FOGENABLE=1. The return of `(0x15,4)` says whether fog exists |
| **0x19** | HWND of the game window (`win_get_hwnd`) | seg518.c:156, before `init` | target window (dx6a does `IDirectDrawClipper::SetHWnd` in windowed mode) |
| **0x1f** | 0x68 | seg316.c:49, before everything | API version (dx6a clamps it to 0x68..0x6a and returns it in `about+8`) |
| **0x25** | 0 | seg518.c:27/127/162 | "wants a timer?" probe: dx6a returns 0. If it returns ≠ 0, the game calls `setstate(0x25,0)` on every timer tick, **from another thread** |
| **0x2e** | gamma float bits (default `0x3f800000` = 1.0; slider + 0.75 in seg076.c:117) | `render_flush_and_flip` (seg059.c:1271) and `thrashed_end_frame` (seg173.c:1092) **after** `pageflip`, when gamma is pending; `screen_set_video_mode` (seg150.c:467); `thrashed_clear_and_flip_restore_state` (seg173.c:172) | gamma: dx6a clamps it to [0,4] and builds the `SetGammaRamp` ramp. Can be ignored at first |
| **0x68** | 0 / 1 per poly (bit 0x1 of the command; 2nd pass of type-3 triangles = 1; seg059.c:851-1029); 1 in lights and glows (seg107.c:1044, seg110.c:945/1856, seg037.c:517/577); 0 elsewhere | | blend: **0 = SRCALPHA/INVSRCALPHA** (normal); **1 = SRCALPHA/ONE** (additive: glows, lights, headlights, 2nd pass); 2 = ONE/INVSRCALPHA; 3 = DESTCOLOR/ZERO. The game only uses 0 and 1. The probe tests `(0x68,1)` |
| **0x6a** | 1 in `render_init_states` and `render_cmd_draw_tri_list_b`; 0/1 per poly (bit 0x80 of the command ⇒ 0); 0 during fx particles (seg082.c:105/138) | forwarded only with state 4 > 0 | ZWRITEENABLE |
| 0x2bd, 0x2bf | – | only with `g_render_flags & 1` (software) | ignore |
| **0x2c2** | 1 (`render_set_states_default_c` seg059.c:243; seg095.c:125); 0/1 in the "a" handlers (software) | | **reaches the driver in the d3d path** (default_c is called directly in the menus and at the end of the showroom). dx6a returns 0 and ignores it. Ignore |

Notes:
- Probe `platform_probe_thrash_states` (seg134.c:83): pairs `(0xd,1) (0xd,0) (4,2) (0x68,1)` (table at
  0x5be7d8). The result is not used.
- States the game **never** passes: 5, 8, 9, 0xb, 0x16, 0x17, 0x18/0x66 (z bias), 0x1e (vertex stride), 0x24 (alpha
  test), 0x28, 0x29, 0x2a, 0x2f-0x36, 0x38/0x39 (old aliases of 0x68/0x6a), 0x65, 0x69, 0x190+. The driver may
  return 0 for them.
- **Implicit state the game assumes** (dx6a default, 0x60006a50):
  - alpha test on with `ALPHAFUNC=GREATER, REF=0`: a pixel with alpha 0 is discarded and does not write Z
    (transparent texels of 1555/4444/8888);
  - stage 0 with COLOR = texture × diffuse;
  - ALPHA = texture × diffuse in the "two args" path; with another capability, only the texture alpha (uncertain
    which holds on today's cards). The game uses the vertex alpha to fade (`thrashed_draw_image_tinted`, text with
    alpha, `0xa0000060` rectangles etc.), so **the vertex alpha must modulate**;
  - no texture (handle 0): the color is the diffuse;
  - default ZFUNC LESSEQUAL. **The additive 2nd pass draws the same triangles with the same z**
    (seg059.c:972-1020), so it needs `<=`.

### Callback table passed in `setstate(0x13)` (0x5c8e58)

| idx | function | use in dx6a |
|---|---|---|
| 0 | `plat_call_timer_dispatch` (0x5804b0) | runs the game timers (to use during waits) |
| 1 | `win_get_hwnd` (0x54f8c0) | |
| 2 | `win_msg_handler_set(msg, fn)` (0x54db30, stdcall) | registers a message handler on the window thread; dx6a does the mode switch via `PostMessage(hwnd,0x465)` + wait (uncertain about the registration) |
| 3 | `win_msg_handler_find(msg)` (0x54dac0) | |
| 4 | `plat_com_set_interface(IUnknown*)` (0x5804c0, stdcall) | the driver hands the DirectDraw object to the game (`g_com_obj`); used only by the video overlay, which is skipped in d3d. **Do not call** |
| 5 | `plat_lock_toggle(enter)` (0x580510, stdcall) | dx6a enters and leaves the game's graphics critical section around `lockwindow`/`unlockwindow` (uncertain) |
| 6 | `plat_output_message(mode, msg)` (0x580560) | 0 = fatal_error, 2 = printf, 3 = OutputDebugString. dx6a sends errors through here |
| 7 | `plat_call_mode2_handler` (0x5805a0) | |

The new driver can ignore the table; at most it uses [6] for fatal errors.

---

## 3. Vertices

### 3.1 Format (0x20 bytes, same as `D3DTLVERTEX`)

| off | field | content |
|---|---|---|
| +0x00 | `float x` | screen pixel, origin at the top-left corner of the **current mode** (640×480 in menus; the chosen resolution in the race). May be exactly w or h (clipping accepts `x <= x1`) |
| +0x04 | `float y` | same |
| +0x08 | `float z` | normalized depth **[0,1]**, 0 = near: `z = bias + scale*(1 - rhw)` (`DEPTH_FIX` seg043.c:18, `CALC_Z` seg059.c:525) |
| +0x0c | `float rhw` | 1/view_z. The view clips at view_z ≥ 1 (znear = 1.0, `screen_set_clip_rect` seg150.c:327), so rhw ∈ (0,1] |
| +0x10 | `uint32 color` | ARGB `0xAARRGGBB`, little-endian (bytes B,G,R,A). Interpolated (Gouraud) |
| +0x14 | `uint32` | **game junk**: the low byte is the clipping *outcode* (1 left, 2 right, 8 top, 4 bottom, 0x10 behind). Sometimes zeroed (seg043.c:271/829, `checked_fix`). In D3D it is the "specular". **The driver must ignore it** |
| +0x18 | `float u` | **normalized** (0..1 = whole texture). Goes past [0,1] with WRAP (state 0xd=1) |
| +0x1c | `float v` | same, v=0 is the first row of the `tupdate` data |

Z scales:
- 3D: `scale`/`bias` come from `rframe_render_view` (seg140.c:290-310):
  - main view without mirror: 1.0/0.0;
  - **with rear-view mirror**: the main view uses 0.8/0.2 (z ∈ [0.2,1]) and the mirror 0.2/0.0 (z ∈ [0,0.2]). The
    mirror sits "in front" by partitioning Z;
  - outside the race: 1.0/0.0 (seg129.c:218, seg134.c:402).
- 2D:
  - static HUD: z = 1.5e-5 (`0x37800080`) and rhw ≈ 1 (`0x3f7fff00`; tables at 0x5baee4 etc.);
  - menus (`quad_set_zw`): z = `g_draw_f_a` = 0.99998 and rhw = `g_draw_f_b` = 1.5e-5. Going through
    `clip_draw_quad`, z is recomputed as `1 - rhw` ≈ 1;
  - cursor: z = 0, rhw = 0.99998;
  - fonts: rhw = 0.99999, z = 0 (`sfont_build_glyph_quad` seg290.c:143);
  - screen borders: z = 0, rhw = 1.0;
  - voodoo video: z = 0.99998, rhw = 1.5e-5.

  None of this matters when state 4 is off, which is the 2D case (`render_set_states_default_a/c`).
- Race fog uses the vertex depth (uncertain: see §8). With EXP table fog, it makes sense for dx6a/D3D to use the
  eye distance = 1/rhw, in world units.

### 3.2 Arguments of the variants

- `drawtri(a,b,c)`, `drawquad(a,b,c,d)`, `drawline(a,b)`: pointers to standalone vertices, which may be on the
  stack or in static buffers. **The driver must copy them immediately**: the buffers are reused right afterwards
  (`QV` at 0x5c2ebc, `g_fan_out`). Quad = fan 0-1-2 / 0-2-3 (`clip_draw_quad` splits it that way, seg043.c:362-389).
- `drawtrifan(ntris, verts)`: `ntris+2` contiguous vertices with a stride of 0x20; fan from `verts[0]`. Ignore
  `ntris <= 0`.
- `drawquadmesh(nquads, verts, idx)`: `idx` = `int32[4*nquads]`; vertices with a stride of 0x20 (the game never
  passes `setstate(0x1e)`).
- `drawlinemesh(nlines, verts, idx)`: `idx` = `int32[2*nlines]`.
- `drawtrimesh(ntris, verts, idx)`: `int32[3*ntris]` (not actually used).

### 3.3 Vertex order and culling

The game does not guarantee the order: mirroring flips x (`clip_set_projection` seg043.c:117), the HUD needles have
arbitrary order, and state 2 is always 0. **Do not cull** with state 2 = 0.

### 3.4 Clipping

The game clips everything 3D and the menu quads against the `clip` rectangle and the near plane before calling the
driver:
- `clip_draw_*` (seg043.c);
- `clip_tri_to_fan`: Sutherland-Hodgman with perspective-corrected u/v (`u*rhw` interpolated and divided again,
  seg043.c:759-830).

The direct HUD draws (seg107/108/110) are **not** clipped, but stay inside the screen. The driver does not need a
scissor, except for `clearwindow`.

### 3.5 3D flow (d3d path, `render_select_draw_handlers` seg059.c:1047)

With `g_render_flags & 8`, the handlers are:
- `render_cmd_draw_quad_c`, `_tri_c`, `_line_c` (= `cmd_*_bc`);
- `render_cmd_draw_tri_list_b`;
- `render_cmd_setstate`;
- `render_cmd_draw_quad_direct`.

Each draw-list command carries a flag that becomes state:

| bit | effect |
|---|---|
| 0x01 | 0x68 = 1 (additive), else 0 |
| 0x02 / 0x04 | u/v source: the vertex's or the command's; with neither, (0,0) (1,0) (1,1) (0,1) |
| 0x08 | fog off (0x15 = 0), else 0x15 = `g_render_ready` |
| 0x20 | "checked" path: raw z, `clip_draw_*_checked` |
| 0x40 | 0xd = 1 (WRAP), else 0 |
| 0x80 | 0x6a = 0 (no Z write), else 1 |

Type-3 triangles with two textures:
- `render_run_tri_list_two_pass` (seg059.c:972), when `g_render_mode` is on: draws all of them with 0x68 = 0 and
  then redraws with 0x68 = 1 and the 2nd texture, **with the same z**;
- `render_run_tri_list_interleaved` (seg059.c:851): no Z, interleaved.

Without Z (`g_render_mode` = 0) the game sorts the polygons (`zsort`). The mode is chosen by the `(z)` column of the
mode list (§5).

---

## 4. Textures

### 4.1 Formats (the number is the `fmt` of `talloc`)

The exe's tables help decode them:
- `g_th_fmtcode` (0x5c5980): FSH image code per format;
- `g_th_fmtbits` (0x5c59a4): bits per pixel.

| fmt | bpp | layout in `tupdate` | who uses it in the d3d path |
|---|---|---|---|
| 1 | 4 | 4-bit indexed + palette | only if the driver advertises it (fonts, via VRAMFONTTYPE) |
| 2 | 8 | 8-bit index + 256-dword **ARGB 8888** palette (`palfmt` = 4) | `texture_convert`, if `fmtcaps[2] != 0` and the image is 0x7b; otherwise never |
| **3** | 16 | **ARGB1555** (bit15 = opaque) | menus (atlas), cars (`mrc_pick_texture_format` prefers 3), video wall, most FSH with binary transparency |
| **4** | 16 | **RGB565** | opaque FSH (preferred if `fmtcaps[4] & 1`), voodoo video |
| 5 | 24 | – | never |
| **6** | 32 | **ARGB8888** (dword `0xAARRGGBB`) | FSH 0x7d, when `fmtcaps[6] & 1` and (`about+0x75 & 0x80`, or `+0x74&0xf == 1` with RAM > 2 MB, or RAM > 4 MB) (seg172.c:1031) |
| **7** | 16 | **ARGB4444** | partial alpha; cars when 3 is missing; fonts (if 8 is missing); sfx with forced fmt 7 (seg172.c:1390+) |
| 8 | 8 | alpha in the high nibble, intensity in the low (A4I4/A4L4) | fonts, if the driver advertises it (`thfont_expand_4bpp_to_8bit`, seg320.c:92) |
| 0xb | 16 | treated as 1555 by the converter | alternative to 3, if advertised (uncertain: in dx6a it is the framebuffer's 555) |

- **Safe minimum set: 3, 4, 6 and 7** (what the null driver advertises). Without 3 and 7 the game goes fatal
  (seg125.c:401-405). Fmt 2 only appears if `fmtcaps[2] != 0`, so it is best left at 0.
- Bits of `fmtcaps[fmt]`:
  - bit0 = good/fast format;
  - value ≠ 0 = exists;
  - **bit2 = not suitable for images with transparency**: the converter and the fonts avoid these formats
    (seg172.c:1023, seg320.c:58/76).

  `palcaps[4]` is the same thing for the palette format. In dx6a, `palcaps[4] = 5`, so fonts do not use palettes.
- **The game indexes `fmtcaps` up to 0xb without checking `+0x2c`** (seg172.c:1041). The table needs at least 12
  entries.

### 4.2 `tupdate` data

- `pixels`: **packed** rows (`w*bpp/8` bytes each, no padding), row 0 at the top, `w×h` from `talloc`. Normally it
  is `buffer+0x10` of a converted FSH image (a 16-byte header before it).
- `palette`: NULL, or 256 × `uint32` ARGB in fmt 1/2. The 4-bit font palette is `&g_palette`, only in fmt 1/2
  (seg320.c:199-202).
- Sizes:
  - powers of 2, mostly square (32/64/128/256, clamped to `[max(+0x10,+0x1c), min(+0x14,+0x20)]`,
    seg172.c:980-991 and 1185-1193);
  - cars (`mrc_alloc_texture(w,h)`) use the image size, a power of 2 between 128 and 256
    (`cardraw_init_session`, seg137.c:452);
  - the menu atlas uses 32 to 256.

  There is no formal guarantee of square or power of 2 (uncertain), which does not matter in modern GL.
- Mipmaps: never.
- Update: `tupdate` can arrive at any time on an already created handle, with the whole image: dashboard, video wall
  per frame, `thrashed_update_texture_from_image`.

### 4.3 `treset` and lifecycle

- There is no `tfree`.
- `treset` wipes everything, and the old handles are no longer used. The game zeroes its own (cursors, atlas) and
  reloads.
- `treset` must return ≠ 0.

---

## 5. `about`: fields read by the game

Field names taken from dx6a's `FUN_60005b80` ("signature", "texturewidthmin"…):

| off | name (dx6a) | what the game does |
|---|---|---|
| +0x00 | signature | `'XFD3'`/`'2FD3'` sets `g_thrash_is_fx` (unused). Any value |
| +0x04/+0x08/+0x0c | size/version/flags | not read |
| +0x10 / +0x14 | texturewidthmin/max | clamp the texture size (seg172.c:980, 1185). Use 2 to 256 (uncertain: can the max be raised? see §8) |
| +0x1c / +0x20 | textureheightmin/max | same |
| +0x2c | number of formats (last index) | `thrash_pick_vram_font_format` compares `fmt <= +0x2c` (seg320.c:73). Use ≥ 0xb |
| +0x30 | `int *fmtcaps` | §4.1; read in seg125.c:400, seg172.c:1000, seg320.c:74 |
| +0x34 | number of palette formats | seg320.c:53 |
| +0x38 | `int *palcaps` | entry [4] (seg320.c:54) |
| +0x3c | `nmodes` | valid modes are `modes[1..nmodes]` (**1-based**; [0] is unused) |
| +0x40 | `Mode *modes` | 0x28 bytes per entry (below) |
| +0x70 | textureramsize | `g_vmem = RAM/2` (seg134.c:199); warning if < 2 MB (seg134.c:230); choice of 8888 and of 256 car textures |
| +0x74 | textureramtype | `(v & 0xf) == 1` ⇒ `g_vmem` fixed at **8 MB** (seg134.c:195-197); **bit 0x8000 (`+0x75 & 0x80`)** ⇒ 256 car textures and 8888 allowed (seg137.c:454, seg172.c:1032) |

**Mode entry (0x28 bytes)**, checked against dx6a's `FUN_60002a30`:

| off | field | use |
|---|---|---|
| +0x00 | w | |
| +0x04 | h | |
| +0x08 | bpp | 15, 16 or 32. `thrash_find_display_mode` compares `((bpp+1)&~1) == 16` (seg520.c:21) |
| +0x0c | pixel format | same codes as `lockwindow` (3 = 555, 4 = 565…). Only copied (`g_surf_*`) |
| +0x10 | flags | bit0 = usable (mandatory); **bit1 must be 0** (seg150.c:378/400) |
| +0x14 | max color buffers | must be ≥ `g_buffers+2` = 2 for the mode to appear (seg150.c:376/398) |
| +0x18 | max buffers with Z | `≥ 2` ⇒ mode marked "(z)" and Z on (`hi`, seg150.c:435); `thrash_find_display_mode` asks for `> 2` |
| +0x1c..+0x24 | – | not read |

Practical requirements:
- **`modes[1]` = 640×480×16 (565)**, with flags=1, +0x14 ≥ 2 and +0x18 ≥ 3 (for `thrash_find_display_mode`). The
  menus always return to mode 1 (`DAT_005bef9c = 1`, seg134.c:366; seg129.c:215), and the whole interface is drawn at
  a fixed 640×480 (`VR_SCREEN`, seg150.c:138).
- The modes in the list must be **4:3** (`w*3 == h*4`). Without a 4:3 mode at 15/16 bpp, `screen_find_video_mode`
  goes fatal (seg150.c:407).
- Memory filter: only modes with `w*h*2 <= g_vmem/2` are accepted (seg150.c:379). For 1600×1200, `g_vmem` ≥ 7.7 MB,
  i.e. `+0x70` ≥ 15.4 MB and `+0x74 & 0xf != 1`. To get high modes, advertise a lot of RAM (e.g. 256 MB) and
  `+0x74 = 0x8000`.
- 32 bpp modes are accepted in the list (only software excludes them). The user can pick one, and then `readrect`
  and `lockwindow` work at 32 bpp.
- The options list shows at most 20 modes (`gfxopt_add_mode_cb`, seg076.c:120).

---

## 6. Framebuffer

### 6.1 Windows and buffers

- The game always asks for **2 buffers** (`setvideomode(…, 2, …)`) and treats 1 as front and 2 as back.
- Drawing and `clearwindow` go to the back buffer.
- **Buffer contents must survive `pageflip`**: after the swap, the back buffer holds the frame from two flips ago.
  The cases that depend on this draw the same thing two or three times, with a flip in between, to cover all the
  buffers:
  - `loadscr_show_slide` (seg118.c:163-172): three times;
  - `loadscr_draw_progress_bar` (seg118.c:256-273): the bar accumulates over the slide without clearing, twice;
  - `netsetup_draw_waiting_text` (seg154.c:308-319);
  - `loadscr_show_named_image` (seg118.c:299-305).

  A driver that discards the back buffer after the flip (plain `SwapBuffers`) **breaks the loading screen**. Use
  persistent buffers, such as alternating FBOs, with flip = blit of the current FBO to the screen.

### 6.2 `lockwindow` and `unlockwindow`

Returned structure:

```c
struct { void *pixels; int pitch; int fmt; int w; int h; }
```

`fmt` codes (`screen_init_surface_from_window`, seg431.c:103):

| fmt | format |
|---|---|
| 2 | 8 bpp |
| 3 or 11 | 15 bpp (555) |
| 4 | 16 bpp (565) |
| 5 | 24 bpp |
| 6 | 32 bpp |
| other | treated as 16 |

dx6a returns 4 (565) or 11 (555) at 16 bpp, and 5 at 32 bpp: a dx6a bug, because the game would read 24.

Uses:
1. **Startup** (`screen_set_display_mode` → `screen_init_surface_from_window(1)` and `(2)`, seg430.c:99-101): locks
   and unlocks only to store the pointer, pitch, w, h and bpp of windows 1 and 2.
2. **`.mad` videos in the d3d path** (`mad_play_file` seg119.c:450, with `g_render_flags & 8` ⇒ `use_textures = 0`
   and `skip_caps = 1`):
   - `ddovl_init` goes straight to mode 2 (software, seg182.c:150-180);
   - each frame: `gfx_set_surface_a()` → `screen_release_surface` → `screen_lock_window(surf, 1)` → `window(1)` +
     `lockwindow` → `yuv_blit_frame` writes 16 bpp RGB in the advertised format, centered, into the **front
     buffer** → `gfx_reset_surface()` → `unlockwindow` + `window(0)` (seg182.c:184-193);
   - **there is no `pageflip`**: whatever is written to window 1 must appear on screen on unlock;
   - before and after the video, the game clears and flips both buffers (`thrashed_clear_and_flip_restore_state`
     seg173.c:160, `thrashed_clear_and_flip_reset_cursors`).

   Rare: only with `NoMovies=0` (intro, victories).
3. **Debug** `cardump_save_frame_tga` (seg033.c:15): window 1, read.

The rest of the `gfx_set_surface(surf)` calls (seg075, seg088, seg091, seg118, seg180) use **memory** surfaces:
byte `+0x1e` is 0 or 0xff and there is no DirectDraw object, so nothing reaches the driver.

### 6.3 `readrect` / `writerect`

- **Lens flare**: 2×2 pixels of the back buffer, already drawn and flushed, at the sun position (`g_sample_x/y`,
  seg106.c:1396). Return ≠ 0 and pixels in the mode's format.
- **Screenshot**: the whole front buffer, `window(1)` (seg153.c:44-55). Before that, if in a replay, the game draws
  and flips one frame.
- `writerect`: never.

### 6.4 `clearwindow`

Color = state 3. Rectangle = last `clip` (§1). Z only with state 4 on (dx6a). At the start of a race frame the `clip`
is the whole screen (`rframe_end_frame` of the previous frame). In menus it is the last rectangle used (uncertain
whether any menu depends on a partial clear).

### 6.5 Frame order

**Race** (`rframe_draw_frame`, seg140.c:407):
1. `render_present_frame(f,f)` (seg059.c:1188), which is the **end of the previous frame**: `window(2)` →
   `flushwindow` → 2×2 `readrect` (sometimes) → `pageflip` → `window(2)` → `clearwindow`;
2. borders (`drawquadmesh`) → sky (with state commands) → world, skid marks, cars, particles (draw list) → weather
   → dashboard → HUD (2D with Z off) → `render_init_states`;
3. when paused: `render_sync_window` (`sync(0)`, `window(2)`) → menu → `render_flush_and_flip` (`flushwindow`,
   `pageflip`, gamma).

Between frames there is no `flushwindow`: the frame stays open until the next `render_present_frame`.

**Menus**: `thrashed_begin_frame` (`window(2)` + clear with Z) → drawing → `thrashed_end_frame` (`flushwindow`,
`pageflip`, waits ≥ 2 ticks of 128 Hz ⇒ **≤ 64 fps**, pending gamma) (seg173.c:1068-1096).

### 6.6 `sync`, `idle`, `flushwindow`

- `sync(0)`: wait for the GPU. Can be `glFinish` or nothing.
- `idle`: not used.
- `flushwindow`: end of scene. In GL it can be a no-op or the batch submission.

---

## 7. Initialization order, mode switch and shutdown

```
platform_init (seg134.c:360)
  platform_load_thrash_ini                       # thrash.ini: Type=d, File, FogSupport, [ENV]
  platform_check_directx_and_load_driver         # LoadLibrary + FreeLibrary of the DLL (DllMain attach/detach)
  platform_init_thrash_driver(3)  (seg134.c:111)
    thrash_init_driver -> thrash_load_driver     # LoadLibrary, 33x GetProcAddress
       setstate(0x1f, 0x68)                      # BEFORE about and init
       about()                                   # signature only
    vid_install_backend_hooks
    platform_init_glide_env -> vid_set_mode(640,480,16)
      -> screen_set_display_mode (seg430.c:48)
         thrash_init(arg=0)  (seg518.c:139)
           win_init(640,480, fullscreen=1)       # WS_POPUP|TOPMOST window the size of the desktop,
                                                 # created and pumped by its OWN THREAD (seg271.c:641)
           setstate(0x12, 0)                     # fullscreen
           setstate(0x19, hwnd)
           setstate(0x13, &callbacks)
           init()                                # 0 = fatal
           setstate(0x25, 0)                     # ≠0 => timer calls setstate(0x25,0) every tick
         about()  -> thrash_find_display_mode(640,480,16,2,1)
         setvideomode(m, 2, 1)
         window(1); lockwindow(); unlockwindow(); window(0)   # describes window 1
         window(2); lockwindow(); unlockwindow(); window(0)   # describes window 2 (g_num_pages = 2)
    selectdisplay(N)                             # dx6a: restore + monitor switch
    setvideomode(1, 2, 1)
    setstate (0xd,1) (0xd,0) (4,2) (0x68,1)      # probe
    setstate(10,2); setstate(0x68,0); clearwindow(); setstate(4,1); setstate(6,1); setstate(2,0)
    setstate(0x15,4)                             # ≠0 => fog available
    about()                                      # +0x70/+0x74 -> g_vmem
  platform_warn_low_texture_ram                  # about +0x70
  screen_set_video_mode(1)                       # == g_mode_cur: only copies the mode entry
  screen_find_video_mode(...,16)                 # about: 4:3 modes; fatal if none
  screen_set_clip_from_rect                      # clip(0,0,640,480)
```

**Mode switch** (seg150.c:417), going into and out of every race:
1. `flushwindow`, `pageflip`, `window(2)`, `setstate(3,0xff000000)`;
2. `clearwindow` + `pageflip`, twice;
3. `setvideomode(sel, 2, hi)`, with up to 10 attempts;
4. `setstate(4,hi)`, `setstate(0x15,4)`, `window(2)`, `setstate(3,0xff000000)`;
5. `clearwindow` + `pageflip`, twice;
6. `setstate(0x2e, gamma)`.

Then come the loading slide and a `treset` (§4.3).

**Entering the menus** (`game_enter_frontend_mode`, seg103.c:479): `render_set_states_default_c`, `setstate(3,0)`,
`thrashed_clear_all_pages(1,0)` (`treset`, `window(2)`, `window(1)`, `window(0)`).

**Shutdown**:
1. `main_run_app_loop` (seg129.c:521-524): `window(2)`, `setstate(3,0)`, `clearwindow`, `pageflip`;
2. `platform_shutdown` → `restore` (seg134.c:450);
3. exit handlers: `screen_shutdown_display` → `thrash_shutdown_ex(1)` → `setstate(0x25,0)`, `restore`,
   `win_shutdown` (seg430.c:13, seg518.c:124). The exact order of the handlers is uncertain.

A fatal error outside the main thread only minimizes the window (seg430.c:26).

**The game never unloads the DLL** on a normal shutdown.

---

## 8. Open questions that only runtime can answer

1. **Fog**:
   - does dx6a's EXP table fog use the eye distance (1/rhw) or the [0,1] z?
   - what is the exact formula and the effective density?
   - do the `fog_set_amount_scaled` values (`5*(100-pct)*scale`) go past 0xfff and become "float bits" (density
     ≈ 0)?

   Measure: log the values of 0xe and 0xf per track and compare captures with dx6/dgVoodoo.
2. **Alpha in stage 0**: in dx6a, there is a branch with only the texture alpha and another with texture × diffuse
   (`DAT_6004e620`). Which one holds on a typical D3D6 card? The game seems to count on the modulation (text
   fading, `thrashed_draw_image_tinted`). Check with a capture.
3. **State 4 × 0x6a**: in dx6a, touching state 4 also touches ZWRITE, and the game's cache does not know that
   (seg059.c:135-181). Reproduce this coupling exactly or keep the two independent? Test particles (seg082) and the
   showroom (seg037) with both variants.
4. **Pixel-center convention** D3D6 (center at the integer) × GL (center at .5): it can shift half a texel in 2D
   quads, fonts and the 32×32 menu tiles. Compare captures.
5. **Window and threads**:
   - the window is created, and its messages pumped, on a game thread (`win_thread_proc`);
   - drawing comes from the main thread;
   - the timer (if 0x25 ≠ 0) runs on another thread.

   Can SDL3 be used with a foreign HWND from another thread (`SDL_PROP_WINDOW_CREATE_WIN32_HWND_POINTER`), or is
   it better to use WGL directly on the window's HDC? How to do the resolution change (exclusive or scaled
   "borderless")? dx6a changes the mode on the window thread (message 0x465).
6. **Video on window 1**: confirm that an `unlockwindow` of window 1 really must present. Run with `NoMovies=0`
   and log the call sequence: the null driver with per-call logging would settle it.
7. **Buffer persistence and number of buffers**: are 2 enough? The slide drawn three times suggests the game
   anticipates up to 3. Confirm that the progress bar comes out right with 2 FBOs.
8. **`clearwindow` limited to `clip`**: does any menu clear with a partial `clip` on purpose? Log the current
   `clip` on every `clearwindow`.
9. **Texture limits**: does raising `texturewidthmax` above 256 change anything (the converter uses
   `min(..., size)`)? Probably no effect, because `size` comes from the game (32 to 256).
10. **Gamma ramp of state 0x2e** in dx6a (the `__ftol` formula at 0x60003e70) and whether the Modern Patch/dgVoodoo
    touch it.
11. **`selectdisplay` after `init`+`setvideomode`**: does the new driver need to recreate the context, or is
    ignoring it enough? Test the real sequence.
12. **Callbacks of table 0x13**: confirm whether any driver calls [4] (`plat_com_set_interface`) and whether the
    game uses the object beyond the overlay (`ddraw_get_object`; `screen_release_surface` with byte `+0x1e` =
    0/0xff). In the d3d path it seems not.
