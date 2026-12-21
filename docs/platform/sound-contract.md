# Contract of the `eacsnd.dll` sound driver

Step 1 of the [sound plan](sound-plan.md). This file covers the **driver** side: what `eacsnd.dll` does. The **game**
side (what it passes and how it reacts) is in [sound-game-contract.md](sound-game-contract.md).

## Sources

- `eacsnd.dll` from the game folder (47,616 bytes, 1999-05-18, md5 `ede5ef8a1fad95c94b785c6400c5a311`). Linked by
  Watcom, base 0x400000. All sections have `VirtualSize` 0, so Ghidra did not read the exports, imports or
  relocations ("Invalid file index").
- Ghidra project `ghidra/eacsnd.gpr`, with the import redone like this:
  1. `tools/ghidra/CreateFunctionsAt.java` as a `-preScript`, to create functions at the 19 exports before the
     analysis;
  2. `ApplyNames.java` with `notes/eacsnd/names.tsv` (the exports) and `notes/eacsnd/globals.tsv` (the IAT, `imp_*`).

  Both TSVs were generated from the PE header by a one-off script.
- Pseudocode in `decomp/eacsnd/functions/` (129 functions; the driver spans 0x401000 to ~0x403400, the rest is
  Watcom runtime). Driver assembly in `decomp/eacsnd/driver_asm.txt` (`tools/ghidra/DumpAsm.java`). With Watcom
  calling COM, the pseudocode confuses arguments and stack variables; at doubtful points, trust the assembly.

Commands (PowerShell):

```powershell
$G = "<ghidra install>\support\analyzeHeadless.bat"; $W = "<project root>"
& $G "$W\ghidra" eacsnd -process eacsnd.dll -noanalysis -scriptPath "$W\tools\ghidra" `
  -postScript ApplyNames.java "$W\notes\eacsnd\names.tsv" "$W\notes\eacsnd\globals.tsv" `
  -postScript ExportDecomp.java "$W\decomp\eacsnd"
# assembly of functions (or "all"):
& $G "$W\ghidra" eacsnd -process eacsnd.dll -noanalysis -readOnly -scriptPath "$W\tools\ghidra" `
  -postScript DumpAsm.java "$W\decomp\eacsnd\driver_asm.txt" 0x402b54 0x4020e0
```

## Summary

- The driver is **a DirectSound output with a circular queue**. It pulls the audio already mixed by the game
  (callback 1, `mixer_render`) and marks a **100 Hz tick by the audio clock** (callback 5).
- The **direct buffers** are DirectSound 3D buffers (with optional EAX). They only exist when:
  1. the `caps` reported **hardware** 3D buffers (`DSCAPS.dwMaxHw3DAllBuffers ≠ 0`, bit 0x20000);
  2. therefore the game offered the 3D sound option in the menu;
  3. with the option chosen, the game passed 0x20000 in `start` (the driver turns 3D on only in `PRIORITY` mode).

  Otherwise, `create3dbuf` returns 0 (`XOR EAX,EAX`), `removebuf` returns -1 and `fxinit` returns -1. DirectSound on
  Windows Vista and later has no hardware acceleration, so **on current Windows the original driver already works
  without direct buffers**. On the game side, with `create3dbuf` = 0 the sounds play through the game's mixer, with
  no loss.
- It does not record: `recordstart` returns -1, and `recordpacket` and `recordstop` return 0.

## The 19 functions

All are `__stdcall` (the `@N` in the name is the size of the arguments). Addresses in `eacsnd.dll`.

| Function | Address | What it does |
|---|---|---|
| `iSNDdllversion@0` | 0x40160c | Returns 0x120005 and clears the caps cache (`g_caps = -1`). |
| `iSNDdirectsetfunctions@32` | 0x401620 | Stores the 8 callbacks (cb1..cb8) and returns 0. |
| `iSNDdirectcaps@4(hwnd)` | 0x401670 | Probes DirectSound and returns the caps (below). Cached after the first time. |
| `iSNDdirectstart@8(caps, hwnd)` | 0x4027dc | Opens the output in the format requested by the `caps` bits (below). |
| `iSNDdirectstop@0` | 0x40282c | Releases the EAX, stops the buffer and releases DirectSound. Returns 0, or -1 if the `Release` fails. |
| `iSNDdirectserve@0` | 0x402b54 | Fills the queue up to the latency target (below). |
| `iSNDdirectmixlatency@0` | 0x4028b0 | `(written_end − play_cursor) × 1000 / rate`, in ms (0 if closed). |
| `iSNDdirectfxinit@12(env, a, b)` | 0x401d98 | Stores the 3 values (reapplied in `start`). Without EAX returns -1. With EAX, translates `env` into an EAX environment (0,2→1; 3→11; 5→4; 10→2; 13→19; 15; 17; 20→16; 23→20; 25→...; the default is 9). |
| `iSNDdirectfxlevel@8(voice, level)` | 0x402e94 | EAX reverb send of the direct voice (`level × const`). |
| `iSNDdirectcreate3dbuf@28` | 0x402fec | Creates a 3D buffer with the sample data. **Returns 0 without hardware 3D.** |
| `iSNDdirectplay3d@32(buf, voice, loop, rate, vol, fx, x, y)` | 0x4030c8 | Duplicates the buffer into the voice (32 voices), applies rate, position, volume and fx, and plays. |
| `iSNDdirectpos3d@12(voice, x, y)` | 0x402f08 | Calls cb7 (pan) and does `IDirectSound3DBuffer::SetPosition(x·k, y·k, ·)`. |
| `iSNDdirectvol@8(voice, vol)` | 0x402e48 | `SetVolume(dB_table[vol])` (table at 0x40bb1e, built at run time). |
| `iSNDdirectrate@8(voice, hz)` | 0x402fac | `SetFrequency(hz)`. |
| `iSNDdirectstopbuf@4(voice)` | 0x403284 | Stops and releases the direct voice, and calls **cb2(voice)** (the game releases the voice state). |
| `iSNDdirectremovebuf@4(buf)` | 0x403074 | Releases the buffer created by `create3dbuf`. Without 3D returns -1. |
| `iSNDdirectrecordstart@16` | 0x40292c | Stub, returns -1. |
| `iSNDdirectrecordpacket@4` | 0x402934 | Stub, returns 0. |
| `iSNDdirectrecordstop@0` | 0x40293c | Stub, returns 0. |

## The caps (`iSNDdirectcaps`)

The driver creates DirectSound (`DirectSoundCreate`), calls `GetCaps` and `SetCooperativeLevel(hwnd,
DSSCL_PRIORITY)`, creates the primary buffer and tests `SetFormat` at each rate. Bits of the returned value:

| Bit | Meaning | Origin |
|---|---|---|
| 0x1 | 8-bit mono | `DSCAPS_PRIMARYMONO \| DSCAPS_PRIMARY8BIT` |
| 0x2 | 8-bit stereo | `PRIMARYSTEREO \| PRIMARY8BIT` |
| 0x4 | 16-bit mono | `PRIMARYMONO \| PRIMARY16BIT` |
| 0x8 | 16-bit stereo | `PRIMARYSTEREO \| PRIMARY16BIT` |
| 0x200 | 11025 Hz | `SetFormat` accepted |
| 0x400 | 16000 Hz | same |
| 0x800 | 22050 Hz | same |
| 0x1000 | 32000 Hz | same |
| 0x2000 | 44100 Hz | same |
| 0x20000 | hardware 3D buffers | `DSCAPS.dwMaxHw3DAllBuffers ≠ 0` |
| 0x40000 | EAX present | EAX probe (0x401c54) with 3D on |

- If no format or no rate passes, the driver reads the primary's current format (`GetFormat`) and returns only that
  format and that rate.
- Errors: -18 (0xffffffee) if `DirectSoundCreate` returns `DSERR_NODRIVER`, -10 if it returns `DSERR_ALLOCATED`, -1
  otherwise.
- `DSCAPS_EMULDRIVER` (0x20) is stored separately (`g_emulated`, 0x40a8f1) and changes `start`.

## The output (`iSNDdirectstart(caps, hwnd)`)

**Order of attempts:** if the driver is not emulated, it first tries `DSSCL_WRITEPRIMARY` mode (writes directly to
the primary); if that fails, or if it is emulated, it uses `DSSCL_PRIORITY` with a secondary buffer.

**Format choice from the `caps` bits the game passes** (the first option present wins):
- **Rate:** 0x800 → 22050, 0x400 → 16000, 0x1000 → 32000, 0x2000 → 44100, 0x200 → 11025. With none, it raises the
  error "NO VALID RATE".
- **Format:** 0x8 → 16-bit stereo, 0x2 → 8-bit stereo, 0x4 → 16-bit mono, 0x1 → 8-bit mono.

**Sizes (in frames):**
- **Buffer, `PRIORITY` mode:** 0.4 s (`rate × 400 / 1000`, a multiple of 16; 8820 frames at 22050). If the driver is
  emulated, 0xa000 frames (1.86 s at 22050). Flags `DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_LOCSOFTWARE`.
- **Buffer, `WRITEPRIMARY` mode:** the size of the primary itself.
- **Initial lead ahead of the write cursor (`g_lead`, 0x40a908):** 20 ms (`rate × 20 / 1000`); emulated, 0x2000
  frames (doubled if 8-bit, and again if mono, because the value is in bytes of 16-bit stereo).
- **Lead limit:** 80% of the buffer.

The buffer is zeroed and set to play in a loop (`Play(0, 0, DSBPLAY_LOOPING)`).

**3D:** if the `caps` passed by the game has 0x20000, `WRITEPRIMARY` mode is skipped (the attempt fails on
purpose). In `PRIORITY` mode, the driver turns on `g_3d`, takes the primary's `IDirectSound3DListener`, probes the
EAX and reapplies the stored `fxinit`.

## The service (`iSNDdirectserve`)

Called by the game (128 Hz timer, under `g_snd_cs`):

1. **Lost buffer** (`GetStatus & DSBSTATUS_BUFFERLOST`): `Restore` + `Play(looping)` and return.
2. Reads the **write cursor** (`GetCurrentPosition(NULL, &write)`), in frames, rounded to 16.
   - If the cursor has not moved for 500 consecutive calls (~4 s), it calls `Play(looping)` again.
3. **Target:** `write + g_lead` (circular). Fills from the written end up to the target, in up to 2 pieces (wrapping
   around the ring), with `Lock`, fill and `Unlock`.
4. **Adaptive lead** (0x402a14, only outside emulated mode):
   - if the written end fell behind the cursor (underrun), it increases `g_lead` by the delay, up to 80% of the
     buffer;
   - if there was slack for 3000 calls, every 10 calls it reduces by 16 frames, as long as the smallest slack seen
     is greater than 16.

**The fill (0x402940, `fill(out, frames)`) is the key point for the SDL driver.** While there are frames to fill:

1. If the current tick's chunk has run out:
   - it calls **cb5()**: the 100 Hz tick, driven by the audio clock;
   - it computes the next chunk: `tick_frames = floor(n × rate / 100) − accumulated`, a multiple of 16 (with
     accumulated remainder; the counter goes back to zero after 30000 ticks). That is 220 or 221 frames per tick at
     22050, rounded to 16.
2. It calls **cb1(out, k)** (`mixer_render`) with `k = min(rest of the tick, rest to fill)`, in **frames**. It
   writes `k << shift` bytes, where `shift` is 2 for 16-bit stereo, 1 for 8-bit stereo or 16-bit mono, and 0 for
   8-bit mono.
3. With 3D on, every 4 fills it scans the 32 direct voices and calls `stopbuf(voice)` on those that stopped (and
   `stopbuf` calls cb2).

In other words, **the game's mixer is called only inside a tick, and cb5 marks exactly 100 ticks per second of
audio produced**. The SDL driver must keep this relationship: cb5 before each 1/100 s of audio, and chunks that do
not cross a tick boundary.

## The direct buffers

Used only with hardware 3D (`g_3d`, 0x40a8f3):
- **Tables:**
  - loaded samples starting at 0x40ace0 (28 bytes each: channels, bits, rate, data pointers);
  - **32 voices** starting at 0x40a960 (28 bytes each: duplicated `IDirectSoundBuffer`, original,
    `IDirectSound3DBuffer`, EAX `IKsPropertySet`, last pan, rate, volume, fx and loop).
- **`create3dbuf`** allocates an entry (0x40131c), copies the format and data (0x401350) and returns the index
  (> 0), or 0 on failure.
- **`play3d`** reuses the original buffer if it has not been played yet; otherwise it does
  `DuplicateSoundBuffer`. Then it takes the 3D and EAX interfaces, applies rate, pos3d, vol and fxlevel, and does
  `SetCurrentPosition(0)` + `Play(loop ? LOOPING : 0)`. Returns 0 if it played, -1 if not.
- **`pos3d`** passes `(x, y)` to cb7 (`snd_calc_pan_vector`, which returns 3 values; the driver keeps 2 of them in
  the voice) and positions the 3D buffer at `(x·k, y·k, ·)`.
- **End of sound:** detected in the fill (the voices that stopped) and reported to the game by cb2 via `stopbuf`.

## Callbacks used by the driver

| cb | Used by | What for |
|---|---|---|
| 1 | `fill` | `mixer_render(out, frames)`, stdcall |
| 2 | `stopbuf` (0x4032bd) and 0x401604 | end/release of the direct voice `(voice)` |
| 3 | error messages (0x401230, `cdecl(char*)`) | the game passes 0, so the messages are discarded |
| 4 | (the game passes 0) | not used |
| 5 | `fill` | 100 Hz audio tick, `()` |
| 6 | (no call in the driver) | not used |
| 7 | `pos3d` (0x402f18) | direct voice pan: `(x, y, out[3])` |
| 8 | data copy in `create3dbuf` (0x40151b, in 0x401350) | decodes the sample to PCM16 (`snd_decode_to_pcm16`) |

## Consequences for the SDL driver

- **Output:** cb1 + cb5 with the tick rule are enough. The format can be fixed at 16-bit stereo; the rate comes from
  the bit the game chooses (the SDL `caps` can offer only the rates and format we want).
- **Latency:** the original stays ~20 ms ahead of the DirectSound write cursor (which in turn is already ahead of
  the play cursor), adaptive up to 80% of 400 ms. A fixed target of ~40 ms in the SDL queue is equivalent.
- **Direct buffers:** the original driver does not offer them without hardware 3D, which is what happens on any
  current Windows. The game plays those sounds through its own mixer when `create3dbuf` returns 0 (game side,
  question 1), so the SDL driver does not need them (decision 1 (a) of the plan). It is enough not to report 0x20000
  in the `caps`, return 0 in `create3dbuf` and fill the 19 pointers, because the game does not test for a null
  pointer.
- **No EAX and no recording:** `fxinit` → -1, `fxlevel` → -1, `record*` like the stubs.
