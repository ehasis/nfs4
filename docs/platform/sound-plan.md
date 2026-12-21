# SDL3 layer 2: sound plan

Approved by the user on 2026-11-28 (branch `sdl3`), after the window, keyboard, mouse and controllers. **Status:** step 1 (contract) done on 2026-11-28: [sound-contract.md](sound-contract.md) (driver) and [sound-game-contract.md](sound-game-contract.md) (game). Decisions (user, 2026-11-28): 1 → (a), no direct buffers; 2 → fixed 40 ms. Step 2 done (`src/sdl/sdl_snd.c`, `SND_DLL_*` macros in seg217) and **validated in the game** (220 s, 0 audio dropouts, Alt+Tab/Alt+Enter OK).

## How it works today

- **The game mixes almost everything itself.** The exe's sound library (mixer, resampler, ADPCM, software reverb, already recompiled) produces the finished audio in `mixer_render(output, frames)` (0x565934, seg365).
- **`eacsnd.dll` is a "sound driver",** in the same spirit as THRASH: a 47 KB DLL on top of DirectSound (it imports only `DSOUND.dll` #1 = `DirectSoundCreate`; recording and EAX, if present, come through `LoadLibrary`/`GetProcAddress`). It is loaded by `snd_load_driver` (seg217, 0x548e2c), which checks the version (0x120005) and fetches the 19 `_iSND*@N` functions.
- **Callbacks the game hands over** (`iSNDdirectsetfunctions@32`, in order):
  1. 0x548c04: stdcall `(out, n)` → `mixer_render`;
  2. `snd_voice_update_thunk` (releases a voice's state);
  3. 0;
  4. 0;
  5. 0x548c50: `call [0x9ef384]`;
  6. `plat_wprintf_flush`;
  7. `snd_calc_pan_vector_thunk` (angles → 3 gains);
  8. `snd_decode_to_pcm16` (decodes s16/u8/XA ADPCM of a sample to mono PCM16).
- **Start via the window thread:** `snd_start_driver` (seg217) posts message 0x8200, handled by `orig_549118` (original asm in `src/game/orig_entries.asm`). The handler:
  1. calls `iSNDdirectcaps(hwnd)`; if the result is ≤ 0, it gives up;
  2. picks the rate from the bits of byte 1 of the caps: 0x800 → 22050, 0x400 → 16000, 0x1000 → 32000, 0x2000 → ... (read the rest);
  3. registers `snd_shutdown` as the exit handler and calls `mixer_init(caps, sndeng_release_voice_state)`;
  4. calls `iSNDdirectstart(caps, hwnd)`;
  5. arms `timer_set_callback(snd_serve_locked)` and the activation callback 0x548dd8.

  On stop (0x8200 with lparam 1, see the game contract), `iSNDdirectstop`.
- **Service:** the 128 Hz timer calls `snd_serve_locked` → `iSNDdirectserve` under `g_snd_cs`. There the DLL **pulls** audio through callback 1 (`mixer_render`) and copies it into the DirectSound buffer.
- **"Direct buffers":** sounds whose EA header has mark 0x92 = 2 (`snd_hdr_*`, seg465) go to the driver's own buffers:
  - `iSNDdirectcreate3dbuf@28` (channels, format, rate, ...); if it returns ≠ 0, the state becomes 3;
  - `play3d@32`, `pos3d@12` (seg383), `vol@8` (seg377), `rate@8` (seg382), `stopbuf@4` (seg217), `removebuf@4` (seg465), `fxlevel@8` (seg494).

  Voices of type 0..2 belong to the game's mixer; type 3 belongs to the driver. According to the call-count log of batch 5 (`build/re/nfs4re.lib5-run1.counts`), direct buffers are used (251 calls to `snd_hdr_remove_direct_buf`).
- **EAX/effects:** `sndeng_fx_init` (seg387) calls `iSNDdirectfxinit(enable, ...)` and then enables the software reverb delay lines.
- **Recording:** `iSNDdirectrecordstart/packet/stop` (network voice).
- **Audio CD** (`mciSendString`, seg015): not used with the Modern Patch, music comes from files. The CD line volume in the Windows mixer (`audio_set_cd_mixer_volume`) is set once.
- This path (DirectSound → AUDIOSES → COM) caused one of the hangs of the SDL3 video driver (overview, "Hangs with the SDL3 driver").

## Plan

1. **`eacsnd` contract,** as with THRASH: decompile `eacsnd.dll` in its own Ghidra project (`ghidra/eacsnd.gpr` → `decomp/eacsnd/`; see how `ghidra/thrash.gpr` was done) and write `notes/sdl3/sound-contract.md` with:
   - the meaning of each `iSND*` function and its arguments;
   - the `caps` bits (rate, 16 bits/stereo, 3D, EAX, recording) and what `start` does with them;
   - how `serve` pulls from `mixer_render`: output format, how many frames, buffer size, latency;
   - the direct buffers: what the driver does with them (decoding through callback 8, pan through callback 7, volume, rate, end of sound through callback 2) and, **above all, whether the game plays them through its own mixer when `create3dbuf` returns 0** (read `snd_hdr_*` in seg465 and who uses state 3);
   - which functions the game actually reaches.
2. **SDL sound driver inside the exe,** in `src/sdl/sdl_snd.c` (compiled like `sdl_plat.c`, `-ei -zp4`):
   - the 19 `iSND*` functions with the same convention (`__stdcall`, same arguments);
   - in seg217, under `NFS4_SDL`, `snd_load_driver` points the `p_iSND*` to them and calls their `setfunctions`, instead of loading `eacsnd.dll`; `snd_unload_driver` closes the audio. The rest of the game does not change;
   - **output:** an `SDL_AudioStream` on the default device (SDL follows the Windows device switch). `serve` keeps the queue at a target latency and tops it up with callback 1 (`mixer_render`) when it drops. It can be called from any thread, with no COM;
   - **direct buffers:** according to decision 1;
   - recording and EAX reported as absent.
3. **Left as is:** the audio CD and the Windows mixer volume (seg015).

## Decisions

1. **Direct buffers (to be decided with the user after step 1):**
   - (a) if the game has a path through its own mixer, the SDL driver does not offer them (the driver becomes output only; the minimum);
   - (b) if it does not, the SDL driver implements a small mixer for them (volume, pan through the game's callback, rate).
2. **Latency:** a fixed target of about 40 ms is recommended; the alternative is to make it configurable in `[SDL] AudioLatency`. To confirm with the user.

## Validation

- The normal static build stays byte-identical, and `tools/headless_check.py` passes (headless has no sound).
- Visible test with the user (`python -I tools/headless_run.py --sdl --keep-save` + `tools/debug/hang_watch.py`):
  - menu music;
  - in the race: engine, skidding, crashes, positional sounds (passing cars, police), reverb in tunnels;
  - volume controls;
  - Alt+Tab and pause;
  - a long session.
- Compare by ear with the current build.
