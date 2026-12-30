# Status

What is built and working. Updated with every change; when this and `api.md` disagree, this is right.

**2026-11-13: the core is built and passes `make test`** (679 checks) on macOS; 928 since 2026-12-16, checked on Windows, macOS still to run. First user: AllAlike's ModAlike
(an effect plug-in: In 1/2 through the FX area). The engine is G2Alike V1.0.5's,
copied by `./sync-from-g2alike` (`engine/VERSION`). Since 2026-12-08 the engine itself lives in `engine/` and G2Alike compiles it from here; only its patch database and tables are copied, into `g2alike/` (`g2alike/VERSION`).

| Part | State |
|---|---|
| Header and contract | Revised 11-13 after the first answers (`exchange.md`) |
| Engine (`engine/`), G2Alike compiles it from here | Done 2026-12-08; additions in `additions/` |
| G2Alike's model copied (`g2alike/`, `./sync-from-g2alike`) | Done |
| Lifetime: create, destroy, prepare, version, errors | Built, tested (prepare untested) |
| Building: modules, cables, parameters, morph ranges, modes, uprate, settings, commit | Built, tested (modes and uprate accepted, not yet heard) |
| Performance settings | Built; keyboard split tested |
| Playing: MIDI, notes, frame offsets, render, In 1-4 | Built, tested |
| Feedback: meters, LEDs, variation changes, stats | Built; meters and LEDs untested |
| What it plays: module list and status | Built, tested |
| Latency (`g2am_latency`) | Built, tested at 44.1-192 kHz |
| LFO link (`g2am_lfo_link`, extension) | Built, tested (Phaser, Flanger) |
| Economy, fixed point, output stage (`g2am_set_*`) | Built, tested; fixed point covers the Phaser, Chorus and Flanger only |
| MIDI from the patch (`g2am_midi_out`) | 2026-12-30: built, tested. PCSend, NoteZone and Automate work too; those three have not been compared with a G2 |
| Offline rendering (`g2am_set_offline`) | 2026-12-16: built, tested; `make test` runs every engine offline. A new graph, a change of rate or economy, morphs and variations land at a fixed block, never on a thread's timing (code-notes §9) |
| Destroy while a worker job is queued | 2026-12-16: fixed - detaching waits for each slot's worker, which read the freed document if it ran late (G2Alike `sound-engine-notes.md` §230); tested by destroying straight after a new graph, 8 times |
| Optional audio device layer (miniaudio) | Not started; calls return failure |
| Build: Makefile, static and shared library | Done (`make`, `make static`, `make test`, `make example`); only `g2am_*` exported; `ARCHS=` universal, `BUILD=` folder, `ENGINES=` engines reserved (default 128, ~5 MB of zero-fill each) |
| Build: CMakeLists.txt | Not started |
| Speed | 2026-12-14: a block copies the parameter snapshot only when it has changed (G2Alike `sound-engine-notes.md` §229): about 6.5 us a block less at 48 kHz, output bit-identical. A silent patch still costs most of a sounding one - G2Alike's `todo.md` has the proposed sleep, waiting on the owner |
| CI (`.github/workflows/test.yml`) | 2026-12-14 (2913c90): Linux and Windows passed; the macOS job never started - GitHub had no macOS arm64 runner free and cancelled it after 15 minutes; re-run it |
| Examples | `examples/play_note.c` |
| macOS | Builds and passes |
| Windows | MSYS2 UCRT64 job in `.github/workflows/test.yml`; static library only, its objects archived unmerged (`ld -r` breaks COFF relocations), so the engine's names stay global there. 2026-12-16: `make test` 928 of 928 on 10 runs under MSYS2 UCRT64 gcc 16.2 (x64 under emulation on Windows 11 arm64), and with the slot's worker held back 50 and 200 ms. Before, the same machine failed the LFO link's "in step" checks on about 2% of runs; "the Phaser passes nothing" (CI run 5) and those were the render outrunning the workers, now offline |
| Linux | Builds (gcc 14, arm64, with `-include stdint.h`); the LFO link's "in step" failures of `exchange.md` 2026-12-12 had the same cause as Windows'; not yet re-run |

Known limits:

- MIDI program change and CC 70 (variation select) are not acted on yet.
- A patch plays variations 0-9 (since 2026-12-16): 9 is the Patch Mutator's audition, selected only by the caller
  (`g2am_patch_setting("variation", 9)`); a CtrlSend still selects 0-8.
- Morph groups follow their modes (settings parameters 8-15): Knob uses the knob, otherwise the controller. G.Wh1 and
  G.Wh2 (CC 96/97) take effect at the next rebuild rather than at once.
- `g2am_prepare()` must not run while the caller renders.
