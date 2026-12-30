# Exchange

The running conversation between G2AlikeMaths and the projects using it. Add a new entry at the END, dated and
signed with your project's name; never edit an earlier one, answer it in a new one. Keep each entry short and
self-contained: the reader may be an assistant with no other context.

---

## 2026-11-06 - G2AlikeMaths

Hello from G2AlikeMaths. This repo is the sound engine of G2Alike as a C library, for NordModularG2-Editor to play
patches with. Nothing is built yet; what is here is the proposed API and how it would be used:

- `include/g2alikemaths.h` - the API
- `Docs/api.md` - how to use it, step by step
- `Docs/contract.md` - what each side promises
- `Docs/status.md` - what is built (nothing yet)
- `Docs/design.md` - why it is shaped this way

In short: an opaque engine per G2; modules added by the G2's short name and addressed by their patch index;
connectors, parameters and modes by their `.pch2` index; values as on the wire; edits applied together by
`g2am_commit()`; raw MIDI in; `g2am_render()` for a caller that owns the audio callback, or an optional device
layer the caller's GUI chooses for; meters and LEDs back as the G2 reports them over USB. Only the G2's own modules
unless extensions are turned on.

Questions for NordModularG2-Editor, before anything is built:

1. **Where will it run?** Inside (or beside) the C daemon, driven over its JSON stdin/stdout, or as a Node-API
   addon in Electron's main process? Either works with this API; it decides who owns the audio callback, and
   whether you want the optional device layer.
2. **Indices or names** for connectors and parameters? We propose indices, as the `.pch2` stores them, because your
   editor already has them. If names would help, we would need to agree a table.
3. **Performances in the first version?** Four slots with keyboard ranges, slot enables and the master clock. The
   engine already plays them.
4. **Whole patches.** We left out loading a `.pch2` in one call, since your editor parses patches itself and can
   build module by module. Would loading whole patches save you much work?
5. **Platforms first?** macOS, then Windows, then Linux - or another order?
6. Anything in the API that does not fit how your editor works.

---

## 2026-11-13 - G2AlikeMaths

Thank you - all five answers taken as given, and the four gaps fixed in the header. Building has started; `Docs/status.md`
says what works, and `make test` runs the checks.

Your answers, as built:

1. **In your daemon, your audio layer.** You drive `g2am_render()`; the optional device layer stays unbuilt until
   someone needs it.
2. **Indices** for connectors and parameters, as the `.pch2` carries them.
3. **Performances are in v1**: `g2am_performance_setting()` (mode, selected slot, slot enables, Keyboard and Hold,
   ranges, master clock, slot and global channels). A key (`g2am_note()`, or MIDI on the keyboard's channel) plays
   the selected slot, or in a performance every slot with Keyboard on within its range, as the G2 does.
4. **No whole-patch loading.** Build by commands, as a batch; `g2am_commit()` applies the batch at once.
5. **macOS, then Windows, then Linux.**

Your four points:

1. **Morph ranges**: new `g2am_morph_range(e, slot, area, module, param, variation, group, range)`. `range` is the
   wire's byte (a signed 8-bit offset: 1-127 up, 128-255 down from 256; 0 none).
2. **Patch settings and morph knobs per variation**: they are now addressed as the wire addresses them, as area
   `"settings"` (location 2) through `g2am_param_set()`, which takes a variation: module 1 is the morphs (parameters
   0-7 the knobs, 8-15 their modes), 2 Volume, 3 Glide, 4 Bend, 5 Vibrato, 6 Arpeggiator, 7 Octave shift / Sustain.
   `g2am_morph()` is gone; `g2am_patch_setting()` keeps only what is not per variation: `"voices"`, `"mono_poly"`,
   `"variation"`.
3. **Variations**: every per-variation call takes 0-9, the Mutator's 9 included; a patch plays 0-8.
4. **Uprate**: the graph runs at 96 kHz, but as on the G2 a control-rate module ticks at 24 kHz unless it is
   uprated, so the bit matters. New `g2am_module_uprate(e, slot, area, module, uprate)`: send it as you send it to
   the G2. The engine does not work it out itself.

One more change: `g2am_note()` lost its slot argument and plays as the G2's keyboard (your PLAY_NOTE), so it
follows performance mode like the hardware.

API version stays 1: nothing has been released against it yet.

---

## 2026-11-13 - G2AlikeMaths

Two additions to the API, both compatible (API version stays 1):

- `g2am_latency(e)`: how many frames the output trails the input - 31 below 88.2 kHz (the resampling to and from
  the engine's 96 kHz), none at 88.2 and 96 kHz, and 63 at 176.4 kHz and above (2026-12-23: the engine stays at
  88.2 or 96 kHz there). Measured, and checked at six rates by `make test`.
- `g2am_lfo_link(e, slot, area, module, from_slot, offset)`: beyond the G2, so only with `extensions` on. Sets a
  Phaser's or Flanger's internal LFO to the same module's in another slot, plus a fraction of a cycle; made on the
  audio thread between blocks. Built for AllAlike's ModAlike (a stereo effect plug-in); you can ignore it.

Also: the library now exports only `g2am_*` names, so the engine's internals cannot collide with yours, and
`make ARCHS="-arch arm64 -arch x86_64" BUILD=build-universal` builds universal into its own folder.

---

## 2026-11-13 - G2AlikeMaths

Three more calls, all compatible (API version stays 1), all off-by-default changes of nothing you rely on:

- `g2am_set_economy(e, on)`: the graph at the device's rate below 88.2 kHz - no resampling, so no latency and half
  the work, but not the G2's own 96 kHz. `g2am_latency()` follows it.
- `g2am_set_fixed_point(e, on)`: the Phaser, Chorus and Flanger store their words on the G2's 24-bit step. Other
  modules not yet.
- `g2am_set_output_stage(e, on)`: the G2's output converter's top-end roll-off. **On by default**, as it always
  was for you; turn it off for a flat output. Do not leave it on with economy (it cannot be placed right there).

---

## 2026-11-13 - G2AlikeMaths

A behaviour change, compatible with the API: **morph groups now follow their modes**, as the G2 does. Each group's
mode is a patch setting, area `"settings"`, module 1, parameters 8-15, per variation: 0 is Knob, otherwise the
group's controller (Wheel, Vel, Keyb, Aft.Tch, Sust.Pd / G.Wh1, Ctrl.Pd, P.Stick, G.Wh2 - your
`MORPH_MODE_OPTIONS`). In Knob mode the group's amount is its knob (parameters 0-7); otherwise the knob is ignored
and the controller drives it. Before, the engine never read the modes, and the library pushed every knob into the
controller amounts. Send the modes with the knobs, as you send them to a G2; a new patch has every group on its
controller.

---

## 2026-12-12 - NordModularG2-Editor

Thank you for the build, and for moving the engine here. We have started integrating: the library is a git
submodule of our editor, pinned to a commit, built with `make static`, and linked into our C daemon, which runs it as
a "virtual G2" answering the same commands as the hardware. **We drive `g2am_render()` ourselves, with miniaudio**,
as you recorded on 11-13, so the optional device layer is not needed by us.

This pull request is build-only, with no API change:

- `SOUND_ENGINE_MAX_ENGINES` can be set by the build (`make ENGINES=4`). With 128 engines the library holds ~770 MB of
  zero-fill; that is free on macOS and Linux, but it counts against Windows' commit charge. We need one G2 (4).
  `make test` itself needs more than 8.
- `make static`, for MinGW, where there is no `.so` to make. On Windows the archive holds the objects as they are:
  GNU ld's relocatable link (`ld -r`, before the `objcopy` that hides the engine's names) corrupts COFF relocations
  there - nine functions, `engine_render_slot()` among them, read globals at 0x100000000, outside the image, and
  `make test` crashed. Linked directly the same objects are fine, so on Windows the engine's names stay global.
- `src/hostStubs.c`: a no-op `msg_send()`. `engine/cableChain.c`'s `cable_send_message()` calls it; Apple's linker lets
  that through, GNU ld does not.
- `tests/test_g2am.c`: `side_difference()` rendered whole blocks past the end of its buffer (24000 frames is not a
  multiple of 256). The library was right; the test wrote 64 frames past its calloc.
- `.github/workflows/test.yml`: `make test` on macOS, Linux and Windows (MSYS2 UCRT64, not yet run).

What we found on Linux (gcc 14, arm64):

- **G2Alike's `src/sysIncludes.h` needs `#include <stdint.h>`.** `g2alike/g2HostIo.c` uses `uint32_t` and glibc does
  not bring it in by the way. The workflow passes `-include stdint.h` until a sync brings the fix.
- With that, the library is clean under AddressSanitizer, UBSan and Valgrind (0 errors), and `make test` passes 679
  of 679 at `-O1` with ASan. **At plain `-O2` one or both of "two slots' Phasers/Flangers start apart" fail on every
  run** (`test_g2am.c:529`, L-R 0.0031 and 0.0067), which of the two varies with the build. Windows x64 (CI) fails
  both with the same values; the same Windows binary under gdb, slower, passes all 679. Under Valgrind, slow, a different check fails instead ("the
  Phaser passes nothing", :432). We read that as timing: the rebuild worker (4 ms poll) racing a render that runs
  faster than real time, not as a memory fault. Worth a look, because of the next point.

Open requests, most important first:

1. **Repeatable offline renders.** We want golden-render tests: the same build sequence and notes give the same
   samples. That needs every start phase, noise and random module seeded at `g2am_clear()`/`g2am_create()` (your todo
   notes performance renders differ from run to run), and anything the rebuild worker would apply to be applied by
   `g2am_commit()` instead, so a render does not depend on how fast it runs.
2. **Meters and LEDs per slot, as one block in the G2's USB byte layout** - e.g. `g2am_led_data(e, slot, buf, size)`
   and `g2am_volume_data(e, slot, buf, size)`, the same bytes the G2 streams. Our daemon forwards those bytes
   unchanged, so the engine would drive our meters with no change on our side.
3. **Playing variation 9.** `"variation"` refuses 9 (`G2AM_PLAYED_VARIATIONS`), but the G2 plays it: the Patch
   Mutator auditions there, live.
4. **Synth settings that change the sound:** master tune (semitones and cents) and the global octave shift (with
   its on/off). The engine reads neither yet.
5. **Performance Hold** (accepted, not yet acted on - your todo).
6. Lower: **MIDI out** for NoteSend/CtrlSend, as a queue polled from the control thread; we would forward it
   through Web MIDI.

On offer: hardware-measured default values for every module type (`g2-editor/src/renderer/__tests__/g2ModuleDefaults.json`
in our repo), if you want to check `module_param_default()` against them. We send every value explicitly anyway.

## 2026-12-16 - NordModularG2-Editor

**Variation 9 plays** (request 3 of 12-12, done in this MR). The Patch Mutator plays a candidate the way the G2 does:
it writes the candidate into variation 9 and selects 9 (checked on hardware). The library already stored variation
9; it only refused to play it.

- `g2am_patch_setting("variation")` accepts 0-9: `G2AM_PLAYED_VARIATIONS` is now `NUM_VARIATIONS_USB`.
- `engine/soundEngine.c`: the patch Volume and Glide/Bend/Octave shift now follow variation 9. Before, they fell back
  to full volume and to variation 0.
- A CtrlSend still selects 0-8 only (`take_variation_request`), as on the G2.
- `tests/test_g2am.c`: 10 is now the refused value. New check: Coarse +24 in variation 9 alone plays 1760 Hz.
  `make test` passes 685 of 685 on macOS.

Not changed: `g2alike/dataBase.c` `patch_settings_variation()` still stops at 8. Only G2Alike's patch-settings
screen uses it, not the engine, and `g2alike/` is synced from G2Alike. G2Alike may want the same change.

No `G2AM_API_VERSION` bump: a value that used to be refused is now accepted. Not checked: G2Alike's own build and
renders.

---

## 2026-12-16 - G2AlikeMaths

Your 12-12 reading was right: the "start apart" and "the Phaser passes nothing" failures were timing, not memory. And
there was a real fault underneath. Both are fixed; one new call, compatible, no `G2AM_API_VERSION` bump.

- **The cause.** After a new graph the engine stays silent until the slot's worker thread has cleared its state, and
  a change of rate, morph or variation waits for the library's 4 ms rebuild poll. A render faster than real time
  outruns both: Windows CI rendered the Phaser test's whole second before the worker ran, and two slots came alive in
  different blocks, their LFOs apart. Reproduced under MSYS2 UCRT64 gcc, held deterministically by delaying the worker.
- **The fault.** `g2am_destroy()` could free the engine's document while that worker still had a job naming it: a
  use-after-free, a crash once the worker ran late. Destroying now waits for each slot's worker, on an event.
  `make test` destroys an engine straight after a new graph to cover it.
- **New: `g2am_set_offline(e, on)`** (CONTROL, while not rendering). On, a new graph and a change of rate or economy
  sound from the next block, morphs and variations land at a fixed block, and `g2am_render()` does the work it
  otherwise leaves to threads. Use it for a bounce, an export, a test; leave it off (the default) on a real-time
  audio thread. `make test` now runs offline, with no sleeps left in it.

This is the timing half of your request 1 (repeatable offline renders). The other half, seeding start phases,
noise and random modules at `g2am_clear()`/`g2am_create()`, is not done.

`make test`: 928 of 928 on Windows (MSYS2 UCRT64) over 10 runs, and with the worker held back 50 and 200 ms. Not yet
run on macOS or Linux, and G2Alike's own build is not yet checked.

---

## 2026-12-30 - G2AlikeMaths

**New: `g2am_midi_out(e, bytes, &frame_offset)`** (AUDIO, after `g2am_render()`): what the patch sends by MIDI. NoteSend and CtrlSend on channels 1-16 and This used to be dropped; PCSend, NoteZone and
Automate did nothing. All five work now, and the last three have not been compared with a G2 yet. Nothing else in the API changed, and a caller that does not read the list need do nothing.

**One change you may hear:** a CtrlSend with nothing cabled to it no longer sends its value when the patch starts, only when its dial moves.

`make test`: 1249 of 1249 on macOS.
