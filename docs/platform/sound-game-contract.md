# Sound contract: the game side

A survey of what `nfs4.exe` expects from `eacsnd.dll` (19 `iSND*` functions, 8 callbacks), made from the game code
alone (`src/game/`, `decomp/nfs4/`, disassembly of the original with `tools/disasm_orig.py`). The DLL side is in
`sound-contract.md`. It complements `sound-plan.md`.

Conventions used below:

- "voice" = index 0..31; output table `SNDOUT(i) = 0x9e6dc0 + 16*i`, whose byte `+5` is the **type**: 0/2 = mixer
  stereo, 1 = mixer surround, 3 = driver buffer.
- Voice record: 100 bytes at `0x9ef3b8`.
- All `iSND*` are `__stdcall` (the callee cleans the stack).

## 1. Direct buffers (mark 0x92 = 2)

**Short answer:** when `create3dbuf` returns 0, the sound **plays through the game's own mixer**, with no error or
loss. The game already treats the direct buffer as optional. Decision 1(a) of the plan works: a driver that always
returns 0 in `create3dbuf` becomes output only. Caveat: the 19 pointers must exist, because there is no null test
(see 1.4).

### 1.1 Creation: `snd_hdr_create_3d_buffer` (0x579a80, `src/game/seg465.c:12-73`)

- **When it runs:** when each bank is loaded (`sndbank_open` 0x548230 → `sndeng_bank_register_entries` 0x563ad0 →
  `sndeng_register_entry` 0x5644ac → this function, once per `0xfd` header; `seg207.c:18`, `seg358.c:34`,
  `seg360.c:339-341`). Also via `sndbank_add_sample` (`seg210.c:30`). It always relocates the data pointer:
  `*d8a = base + v88` (`seg465.c:55`). That is the pointer the mixer uses later.
- **Only with `v92 == 2`:**
  - format: `v83 == 7` (XA ADPCM) → 3; `v83 == 9` → 4; `v83 == 0` and 16 bits → 0; `v83 == 0` and 8 bits → 2;
  - call:
    `*d93 = create3dbuf(channels, format, rate_Hz, v85, loop_start v86, loop_end v87, data_ptr)` (`seg465.c:68`);
  - the result goes into the tag 0x93 field (4 bytes in the file);
  - **only if ≠ 0** the value of 0x92 in the header becomes 3 (`seg465.c:69-70`; confirmed in Ghidra
    `decomp/nfs4/functions/0x579a80.c`).
- **If it returns 0:** `*d93 = 0` stays and 0x92 remains 2. The function's return is always 8, so the bank loads
  the same.

### 1.2 Sound start: `snd_start_sample_from_header` (0x579560, `seg463.c:23-137`)

It rereads the tags on every start. The type comes from the header's 0x92:

- `if (type != 0 && type != 2)` (`seg463.c:89`): **type 2 goes straight to the mixer path**, same as type 0:
  - gains with `mix_calc_pan_gains(_abs)`;
  - `sp[5] = 2`;
  - `mixer_start_channel` (`seg463.c:113-136`).

  That is, a header whose `create3dbuf` failed plays through the mixer.
- Type 1 = mixer surround (only in `RAIN.BNK`).
- **Type 3:** `play3d(*d93, voice, loop, rate_Hz, vol, fx, angle, elevation)` (`seg463.c:106-107`):
  - if the return is ≥ 0, `sp[5] = 3` and that is it;
  - **if it is < 0, `type = 0` and the sound goes to the mixer** (`seg463.c:111`). The header stays 3, so the next
    start tries `play3d` again.

`play3d` arguments:

| # | arg | origin / unit |
|---|-----|-----------------|
| 1 | buf | value returned by `create3dbuf` |
| 2 | voice | 0..31 (`slot`) |
| 3 | loop | 1 if tag 0x87 (loop end) > 0 and the zone mode ≠ 2 (`seg463.c:70-81`) |
| 4 | rate | **Hz**: `pitch * (1/4096) * sample_rate` (pitch 4.12, `g_float_a` = 0.000244140625 at 0x5ab40c; `seg463.c:106`) |
| 5 | vol | final voice byte `v[0x2d]`, 0..127 (`seg360.c:213`; computed in `sndeng_update_voice_volume`, `seg376.c:9-31`) |
| 6 | fx | reverb send level: `v[0x34] * fx_slot0.value * v[0x35] / 0x3f01`, ~0..64 (`seg360.c:211`) |
| 7 | angle | u16, 0x10000 = 360° (`req+0x10`); if the request is not positional, `(pan - 0x40) << 8` (`seg463.c:102-105`) |
| 8 | elevation | s16 clamped to -0x4000..0x3fff (±90°) (`req+0x12`); 0 if not positional |

### 1.3 Who tests type 3 afterwards

Type 3 is in `SNDOUT(i)[5]`. In all the cases below, types 0..2 go to the mixer.

| Game function | Driver call (type 3) | Arguments / units | Evidence |
|---|---|---|---|
| `sndeng_update_voice_pan` 0x566710 | `vol(voice, vol)` | vol = `v[0x2d]`, 0..127. Called by `snd_set_volume`, by the master volume and by the sound engine tick | `seg377.c:39-41`; `seg233.c:32,40`, `seg226.c:20`, `seg245.c:85` |
| `sndeng_set_voice_rate` 0x567da0 | `rate(voice, Hz)` | `(int)(pitch_4.12 / 4096 * sample_rate)`, in **Hz**. The mixer receives the same value ÷ mixer rate × 65536 (16.16 step). Called by `snd_set_pitch`, `snd_set_bend` and by the tick's vibrato | `seg382.c:13-29`; `seg239.c:15`, `seg244.c`, `seg245.c:39` |
| `sndeng_set_voice_pan` 0x567e60 | `pos3d(voice, angle, elev)` | angle u16 (0x10000 = 360°), elev clamped to -0x4000..0x3fff (`snd_set_pan`, `seg240.c:15-19`) | `seg383.c:22-26` |
| `snd_stop_buffer` 0x5493c0 | `stopbuf(voice)` | the return is passed through. Other type: -7 | `seg217.c:233-242` |
| `mix_set_channel_fx_level` 0x57cb00 | `fxlevel(voice, level)` | level ~0..64 (formula in the table above, `seg388.c:40`) | `seg494.c:9-19` |
| `snd_hdr_remove_direct_buf` 0x579c5c | `removebuf(buf)` | buf = content of tag 0x93. Only with 0x92 == 3; otherwise returns 0 without calling | `seg465.c:77-104` |

Details:

- `removebuf` runs at unload: `sndeng_unload_bank_entry` → `sndeng_unregister_entry` (`seg379.c:22`,
  `seg360.c:350-366`).
- **Original bug:** the byte marked with 2 is the cursor *after* the value of 0x92 (confirmed in the asm: `mov
  ebp,[esp]` after tag 0x92, and then `mov byte ptr [ebp],2`). By the data scan, that byte is the next tag (0x88 or
  0x93), not the value. 0x92 stays 3.
- **End of a direct buffer's sound:** what releases the voice (`v[0xc] = 0`) is only
  `sndeng_release_voice_state`. In the mixer it is called by the `mixer_init` callback; for the driver, it is
  **callback 2**. A driver that accepts buffers must call it at the end of the sound and in `stopbuf`, otherwise the
  voice stays stuck.

### 1.4 Null pointer / missing driver

- No call tests the pointer (`seg465.c:68`, `seg463.c:107`, `seg377.c:41`...). If `GetProcAddress` returned NULL for
  a function, the game would call address 0. That is why the SDL driver must fill the 19 pointers, even if some are
  stubs.
- Without the DLL (`snd_load_driver` < 0), `snd_init` fails (`seg221.c:25-28`, `seg217.c:249-251`) and
  `snd_ready_flag` stays 0. All sound APIs return -10 (`seg207.c:11`, `seg210.c:13` etc.) and no bank is registered:
  the game has no sound, but does not break.

### 1.5 Which sounds have mark 0x92 = 2

A scan of all `BNKl` banks in `Data/`, including those inside `.viv`. The headers follow the `snd_hdr_next_tag`
format, and the value of 0x92 is always 1 byte.

| Value of 0x92 | Headers | Where |
|---|---:|---|
| 2 | 3552 | all car banks (`Cars/*/car.viv`: `careng.bnk`, `scareng.bnk`, `ocareng.bnk`, i.e. the **engine**); `ENGINE.BNK`/`SENGINE.BNK` (13 each); `GEN.BNK` (27 of 47); `SIREN.BNK` (6 of 42); `GENOCAR.BNK` (2); `FESFX.BNK` (1); the `tramNN*.bnk` (track ambient sounds, most of them) |
| 1 | 6 | `RAIN.BNK` (surround) |
| absent | ~7900 | **speech** (`Audio/Speech/*`, police `IPSPCH*.VIV`: none has 0x92), Showcase, `CRATE`/`TRUCK`/`LIMO`/`PUTT`... |

- Codecs with 0x92 = 2: PCM s16 (`v83 = 0`, mono and stereo) and XA ADPCM (`v83 = 7`). Rates: almost all 22050 Hz,
  some 11025/44100/16000/8000.
- The **music** does not use banks: it is `.ASF` in `Data/Audio/Music` played as a stream.
- The engine sound (`audioeng_mix_callback` 0x42f350, `seg019.c:106`) is exactly the largest user of direct
  buffers: it changes the volume, pitch and pan of each layer on every tick.

### 1.6 Run-time evidence: no direct buffer is playing today

Source: `build/re/nfs4re.lib5-run1.counts`, a run with engine (`audioeng_mix_callback` 14241).

- `snd_start_sample_from_header` = 1168 and `mixer_start_channel` = 1179, of which 11 come from the original code
  (the stream). That is, **all 1168 starts went to the mixer**: no `play3d` succeeded.
- `mixer_stop_channel` = 1178 ≈ starts.
- Driver callbacks 2, 7 and 8 = 0.

In that session, `create3dbuf` returned 0 (or was never called with 0x92 = 2 accepted), and the engine came out
through the game's mixer.

## 2. Arguments of each `iSND*` and of the callbacks

### 2.1 Load: `snd_load_driver` 0x548e2c (`seg217.c:100-136`)

- `iSNDdllversion@0()` must return **0x120005**; otherwise the result is -11 (`seg217.c:111-112`).
- `iSNDdirectsetfunctions@32(cb1..cb8)` (`seg217.c:114-117`). Signatures checked in the original asm:

| # | Address | Convention | Signature | Does |
|---|---|---|---|---|
| 1 | 0x548c04 | stdcall, `ret 8` | `void (void *out, int nframes)` | `mixer_render(out, n)` (`orig_entries.asm:638-642`) |
| 2 | 0x548be0 | stdcall, `ret 4` | `void (int voice)` | `sndeng_release_voice_state(voice)`: releases the voice at the end of the sound (`seg364.c:121`) |
| 3, 4 | 0 | — | — | — |
| 5 | 0x548c50 | no arguments, `ret` | `void (void)` | `call [g_snd_update_cb]` = `snd_update_voices` 0x54b760 (`orig_entries.asm:647-649`, `seg221.c:18-19`): **the sound engine tick** (see below) |
| 6 | 0x548c14 | cdecl, varargs | `void (char *fmt, ...)` | `wprintf` + `fflush`: debug log |
| 7 | 0x548bec | stdcall, `ret 0xc` | `void (u32 angle, u32 elev, float out[3])` | `sndeng_calc_pan_gains` (`seg365.c:33-44`): direction vector, not gains (see below) |
| 8 | 0x548c58 | stdcall, `ret 0x24` (9 args) | `int (u8 *src, int mode, int channels, int skip, int end, int n, short *dst, int no_output, int unused)` | decodes `n` frames (mode 0 = s16, 2 = u8, 3 = XA ADPCM; **mode 4 is not handled**) and writes **mono PCM16** to `dst`; with `end > 0`, writes only frames `skip..end`; returns 0 (`seg217.c:47-98`) |

Callback details:

- **Callback 5 = the sound engine tick.** It is the **only** path to `snd_update_voices`: no other code calls it
  (grep for `g_snd_update_cb`). This tick does:
  - envelopes, LFO, volume ramps and the end of voices by envelope;
  - the `g_snd_cbtab` table, where `audioeng_mix_callback` lives (car engine, `seg019.c:298`).

  **The SDL driver must call it periodically.** By the counts, it runs at ~100 Hz in audio time:
  - lib5-run1: 29893 ticks for 38255 `serve` calls at 128 Hz, i.e. ≈ 299 s and ≈ 100/s;
  - `nfs4re.counts`: 19428 / (26029/128) ≈ 96/s.

  The exact rate is in the DLL.
- **Callback 7:**
  - output: `out[0] = sin(e)*sin(a)`, `out[1] = -cos(e)`, `out[2] = sin(e)*cos(a)`, scaled so 65536 = 1.0;
  - input: `e = 0x400 - (elev >> 6)` in the quadrant table, `a` = u16 angle;
  - 16.16 sine table at 0x5c6884; constants 2^-16 (0x5aaa44) and -1.0 (0x5aaa4c);
  - elev 0 = horizontal plane.

### 2.2 `caps(hwnd)`

Called in two places:

- **`snd_open_driver_get_caps`** 0x54909c (`seg217.c:150-162`): ORs 0x10000 into the result if it is > 0, and
  returns -1 if the DLL does not load.
- **Handler 0x8200** (`orig_entries.asm:736-741`): the return is only tested as `≤ 0` → give up, and
  `g_snd_thread_result` receives that value. If it is exactly 0, `snd_init` thinks it succeeded, but without
  `mixer_init` or a timer: an edge case.

The bits are **not** read from the return in the handler, but from the format chosen earlier by
`snd_pick_output_format` 0x549b64 (`seg221.c:62-104`), which intersects the caps with the request from
`audio_init_system` (`seg015.c:160-197`).

| Bit | Meaning (by use in the game) | Evidence |
|---|---|---|
| 0x01 | u8 mono output | `mixer_select_output_format`, `seg365.c:127-144` (converter 0x404, 256 bytes/block) |
| 0x02 | u8 stereo | same (0x408, 512 bytes) |
| 0x04 | s16 mono | same (0x40c, 512 bytes) |
| 0x08 | s16 stereo | same (0x410, 1024 bytes) |
| | preference: 8 > 2 > 4 > 1; normal request: `opt_a` 0 = 16 bits, 1 = 8 bits; `out_mode` 1 = mono | `seg221.c:82-89`, `seg015.c:181-191` |
| 0x100 | rate not handled in 0x8200 (8000?): gives **error -8** | `orig_entries.asm:805-815` |
| 0x200 | 11025 Hz | `orig_entries.asm:805-808` |
| 0x400 | 16000 Hz | `:790-793` |
| 0x800 | 22050 Hz (preferred, always requested: 0x80x) | `:742-744`, `seg221.c:90-101` |
| 0x1000 | 32000 Hz | `:795-798` |
| 0x2000 | 44100 Hz | `:800-803` |
| 0x10000 | set by the game: "driver present" | `seg217.c:159-160` |
| 0x20000 | **3D sound**: enables the 3D output option in the menu (`g_audio_out_mode = 2`, the default when it exists, `seg103.c:152-155`); goes into the requested format if 3D mode is active (`0x20808` etc.) | `seg015.c:26-41`, `seg015.c:174-191`, `seg221.c:76-79,102-103` |

- The chosen rate goes to `g_mix_rate` (word 0x9e6d70).
- The high word 0x9e6d72 (`snd_set_word_9e6d72`, 0 or -50 by `opt_b`) only adjusts the choice of the mixer's
  resample kernel.
- 0x20000 changes nothing in the mixer: `mixer_select_output_format` only looks at 8/2/4/1. It only reaches the
  driver through `start`. It is therefore the DLL that decides whether to create 3D buffers.

### 2.3 Other functions

- **`start(fmt, hwnd)`:**
  - in handler 0x8200: `start(fmt, hwnd)` with the full format, e.g. 0x808 or 0x20808
    (`orig_entries.asm:762-768`). It comes after `mixer_init(fmt, sndeng_release_voice_state)` and the fx hook;
  - return < 0: sound is turned off (`snd_init` → `snd_stop_driver`, `g_audio_ok_b = ae_enabled = 0`,
    `seg015.c:193-195`);
  - it is also called on **window reactivation**: `orig_548dd8` with `wparam` ≠ 0 does `start(fmt, hwnd)` under
    `g_snd_cs` (`orig_entries.asm:675-696`, dispatched by `win_on_activate`, `seg271.c:362-366`).
- **`stop()`:**
  - in handler 0x8200 with **lparam** = 1 (`snd_stop_driver` posts `win_post_msg(0x8200, 1, 0, 0)`, whose 2nd
    argument is the lparam, `seg271.c:122`): it first disarms the timer and the activation callback; the return is
    ignored (`orig_entries.asm:713-734`);
  - on **window deactivation**, under `g_snd_cs` (`orig_entries.asm:697-705`). The timer keeps calling `serve` with
    the driver stopped.
- **`serve()`:**
  - called only by `snd_serve_locked` 0x5490f0 (`seg217.c:178-184`), under `g_snd_cs`, the same lock as the
    `snd_lock` of the whole sound API (`seg245.c:121-133`);
  - it is the timer's user callback (`timer_set_callback`, `orig_entries.asm:771-773`). It runs on the
    `timer_callback_thread_main` thread, woken on every tick of the **128 Hz** timer (`seg134.c:407`,
    `seg216.c:46-58,118-119`); late ticks coalesce;
  - no arguments, return ignored;
  - inside it, the DLL calls callbacks 1 and 5, that is, `mixer_render` and the tick run under the lock.
- **`mixlatency()`, `recordstart/packet/stop`:** **are never called.** In the whole exe, the only reference to the
  pointers 0x9e6d84..0x9e6d90 is the write in `snd_load_driver` (byte search in `.code`: one hit each,
  0x548f20/56/6e/86).
- **`fxinit(type, c, d)`:**
  - called only by `sndeng_fx_init` 0x568500 (`seg387.c:11-21`): `fxinit(enable, fx_slot0.c, fx_slot0.d)`;
  - in practice it comes from `snd_set_fx_slot(0, value, tbl[layer], -1, -1)` (`seg017.c:1522,1563,1581`), that is,
    `fxinit(track_zone_reverb_type (0 = off), -1, -1)`;
  - it is also called in handler 0x8200 by the hook 0x9e6dbc with slot 0's `enable` (`orig_entries.asm:757-760`);
  - the return is ignored;
  - with `enable` ≠ 0, the game turns on **its own software reverb** (delay lines) regardless of the driver.
- **`fxlevel(voice, level)`:** only for type 3 voices (1.3).

## 3. `mixer_render(out, n)` (0x565934, `seg365.c:337-345`)

- **`n` = frames** (sample frames), not bytes:
  - the mixer renders in blocks of up to 256 frames (`mixer_render_block`);
  - `out` advances `g_mx_frame_bytes` per block: 0x400 = 256 × 4 for s16 stereo (`seg365.c:130-142`).
- **Output format:** given by bits 8/2/4/1 of the `fmt` passed to `mixer_init` (`seg365.c:97-124`):
  - with the normal request (0x808 / 0x20808) it is **interleaved s16 stereo** (L, R), 4 bytes per frame;
  - on the float path, the converter is `mix_convert_f32_to_s16` (`seg484.c:6-31`), which reads `frames*2` floats
    and saturates;
  - the other formats: u8 stereo, s16 mono, u8 mono.
- **Rate:** the mixer does not deduce it from `fmt`. It comes from `g_mix_rate`, written by handler 0x8200 before
  `mixer_init` from the rate bits (2.2). It is used in the resample step (`seg463.c:129`, `seg382.c:22`) and in the
  reverb delay lines (`seg387.c:16`).
- The size of each request is up to the DLL. By the lib5-run1 average, that is 55359 calls over ~299 s ≈ 185/s,
  i.e. ~120 frames per call at 22050 Hz (estimate).

## 4. What is reached at run time

- **Format of `build/re/*.counts`** (`HANDOFF.md:118`): `all  via_hook  address  name`. Column 1 is every call
  (`__PRO`); column 2 is only those that came in through the hook from the original code or from the DLL.
- The `iSND*` are not counted (they belong to the DLL); the numbers below are inferred from the game's wrappers.

| `iSND*` / callback | lib5-run1 (run) | nfs4re.counts (menus, normal output) | Basis |
|---|---:|---:|---|
| dllversion + setfunctions | 1 load (`snd_load_driver` 4, the rest exit early) | 1 (3) | `seg217.c:105-106` |
| caps | 4 (`snd_open_driver_get_caps` 3 + handler) | 3 | |
| start | 1 + reactivations (not counted: `orig_548dd8` is asm) | 1 + ? | |
| stop | 0 + deactivations | 1 (`snd_stop_driver` 1) + ? | |
| serve | **38255** | 26029 | `snd_serve_locked`, column 2 = column 1 |
| cb1 `mixer_render` | **55359** (all from the DLL) | 35873 | |
| cb5 tick | **29893** (all from the DLL) | 19428 | `snd_update_voices` |
| cb2 / cb7 / cb8 / cb6 | **0 / 0 / 0 / 0** | 0 | thunks 0x548be0 / 0x548bec / 0x548c58 / 0x548c14 |
| create3dbuf | ≤ 270 (the parser ran 270 times; how many with 0x92 = 2 is unknown) | ≤ 19 | `snd_hdr_create_3d_buffer` |
| play3d | **0 successful** (1168 starts → 1168 `mixer_start_channel`) | 0 | 1.6 |
| removebuf | 0 (only with 0x92 == 3; `snd_hdr_remove_direct_buf` ran 251 times and exited early) | 0 | |
| vol / pos3d / rate / stopbuf / fxlevel | 0 (only for type 3; the dispatchers ran 7483 / 18335 / 13412 / 786 / 1083 times, all to the mixer) | 0 | |
| fxinit | 18 (`sndeng_fx_init`) | 1 | |
| mixlatency, record* | never (no code calls them) | never | 2.3 |

**Conclusion for the SDL driver:** the set really exercised today is dllversion, setfunctions, caps, start, stop,
serve, fxinit, with callbacks 1 (`mixer_render`) and 5 (~100 Hz tick). The others can be stubs:

- `create3dbuf` → 0;
- `play3d` → -1;
- `removebuf`, `vol`, `pos3d`, `rate`, `stopbuf`, `fxlevel` → 0;
- `mixlatency` → some value;
- `record*` → error.

## Open questions

- **What was lib5-run1's output mode** (stereo or 3D with 0x20000)? It is not known whether the mixer was used
  because 3D mode was off or because the DLL refused `create3dbuf`. This does not change the decision, but it
  changes the by-ear comparison: in 3D mode with the original `eacsnd`, the engine might have come out through
  DirectSound3D. To confirm: log the `fmt` of `start` or the return of `create3dbuf`.
- **What `create3dbuf` returns on failure:** the game only tests ≠ 0, so a negative return would count as success.
  Confirm in the DLL.
- **The exact rate of callback 5** (~100 Hz is an inference from the counts) and how much `serve` asks of
  `mixer_render` at a time: check in the DLL.
- **Exact meaning of tag 0x85** (passed to `create3dbuf` and to the mixer as `s1`): by EA convention, number of
  samples; `seg463.c` calls it "loopflag". No impact if the driver does not accept buffers.
- **Use of the `stopbuf` value:** it goes up through `snd_stop_buffer`, but `snd_stop_voice` ignores it
  (`seg238.c:26,31`).
- **Format 4 (`v83 == 9`):** no sound with 0x92 = 2 uses it, and callback 8 does not decode it.
- **Music:** 11 calls to `mixer_start_channel` come from the original asm 0x57c5f4, presumably the stream player
  (`.ASF`). Not checked.

### Answered from the driver side (main agent, see [sound-contract.md](sound-contract.md))

- **Failure return of `create3dbuf`:** 0 (`XOR EAX,EAX` at 0x402ffe). It is never negative.
- **3D:** the driver only turns on 3D (`g_3d`) when `start` receives 0x20000, and the game only offers that option
  when the `caps` reports hardware 3D buffers. On current Windows DirectSound has no hardware 3D, so lib5-run1 almost
  certainly ran in stereo, without direct buffers.
- **Rate of callback 5:** exactly 100 per second of audio produced. In the fill (0x402940), cb5 is called before
  each 1/100 s, and `mixer_render` receives chunks that do not cross the tick (220 or 221 frames at 22050, rounded
  to 16).
