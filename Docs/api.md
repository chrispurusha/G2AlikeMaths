# Using G2AlikeMaths

Step by step, against the API in `include/g2alikemaths.h`. See `status.md` for what is built and tested; every
example here is exercised by `tests/test_g2am.c`. Every call returns 0 on success and a negative
number on failure, with the reason in `g2am_last_error()`; the examples check that once, in `check()`.

## 1. Addressing - the same as the patch file

| What | How it is given | Example |
|---|---|---|
| Slot | 0-3 for A-D | `0` |
| Area | `"voice"`, `"fx"`, or `"settings"` for the patch settings (location 2) | `"voice"` |
| Module | its index in the patch, 1-127, chosen by the caller; in `"settings"` the setting, 1-7 | `3` |
| Module type | the G2's short name | `"OscB"`, `"EnvADSR"`, `"2-Out"` |
| Connector | its index among the module's inputs, or among its outputs, as the `.pch2` stores it | OscB's `Out` is output 0 |
| Parameter | its index in the module, as the `.pch2` stores it | OscB's `FreqCoarse` is 0 |
| Mode | its index among the module's modes | |
| Variation | 0-9: 0-7 on the panel, 8 the ninth, 9 the Mutator's; a patch plays 0-8 | `0` |
| Value | the G2's own: 0-127, or 0..n-1 for a list | `64` |

A cable runs from an output to an input, or from an input to another input (a chain, as the G2 allows). The
library works out what feeds what, as the G2 does.

## 2. Create an engine

```c
#include "g2alikemaths.h"

static void check(g2am_engine * e, int result) {
    if (result < 0) {
        fprintf(stderr, "g2am: %s\n", g2am_last_error(e));
    }
}

g2am_config config = {
    .api_version = G2AM_API_VERSION,
    .sample_rate = 48000.0,
    .max_frames  = 512,
    .extensions  = 0,   // the G2's own modules only
};
g2am_engine * e = g2am_create(&config);

if (e == NULL) {
    fprintf(stderr, "g2am: %s\n", g2am_last_error(NULL));
}
```

One engine is one G2: four slots, its own voices. Several engines share nothing.

## 3. Build a patch

A playable voice: the keyboard's gate opens an envelope, which shapes an oscillator into both outputs.

```c
check(e, g2am_clear(e, 0));

check(e, g2am_module_add(e, 0, "voice", 1, "Keyboard"));
check(e, g2am_module_add(e, 0, "voice", 2, "OscB"));
check(e, g2am_module_add(e, 0, "voice", 3, "EnvADSR"));
check(e, g2am_module_add(e, 0, "voice", 4, "2-Out"));

//                             from module, connector, is_output -> to module, input
check(e, g2am_cable_add(e, 0, "voice", 1, 1, 1, 3, 1));   // Keyboard Gate  -> EnvADSR Gate
check(e, g2am_cable_add(e, 0, "voice", 2, 0, 1, 3, 0));   // OscB Out       -> EnvADSR In
check(e, g2am_cable_add(e, 0, "voice", 3, 1, 1, 4, 0));   // EnvADSR Out    -> 2-Out InL
check(e, g2am_cable_add(e, 0, "voice", 3, 1, 1, 4, 1));   // EnvADSR Out    -> 2-Out InR

check(e, g2am_commit(e));   // everything above reaches the audio thread together
```

A module starts with the G2's default for every parameter and mode, in every variation. Nothing sounds, and nothing
changes on the audio side, until `g2am_commit()`.

Taking a module away takes its cables with it: `g2am_module_remove(e, 0, "voice", 2)`.

## 4. Turn a dial

```c
check(e, g2am_param_set(e, 0, "voice", 2, 0, 0, 76));   // OscB FreqCoarse, variation 0, an octave up
check(e, g2am_commit(e));
```

The value is the G2's 0-127, exactly what the editor sends the G2. Committing after every movement is fine: a
commit costs the same for one change as for a hundred.

Variations: set a parameter in any of them; which one plays is a patch setting.

```c
check(e, g2am_patch_setting(e, 0, "variation", 3));
```

Patch settings are parameters too, per variation, in area `"settings"`, exactly as the wire addresses them: module
1 is the morphs (parameters 0-7 the eight knobs, 8-15 their modes), 2 Volume, 3 Glide, 4 Bend, 5 Vibrato,
6 Arpeggiator, 7 Octave shift and Sustain. What is not per variation - `"voices"`, `"mono_poly"`, `"variation"` -
goes through `g2am_patch_setting()`.

Morphs: a range on the parameter, then the group's knob.

```c
check(e, g2am_morph_range(e, 0, "voice", 2, 0, 0, 7, 12));   // OscB Coarse +12 under group 7, variation 0
check(e, g2am_param_set(e, 0, "settings", 1, 7, 0, 127));    // group 7's knob, full: an octave up
check(e, g2am_commit(e));
```

The range is the wire's byte: a signed 8-bit offset, 1-127 up, 128-255 down (from 256), 0 none.

Uprate, as the editor works it out and sends it to a G2: `g2am_module_uprate(e, slot, area, module, 1)`. The graph
runs at 96 kHz, and a control-rate module ticks at 24 kHz unless uprated, as on the G2.

## 4a. A performance

```c
check(e, g2am_performance_setting(e, "mode", 1));
check(e, g2am_performance_setting(e, "keyboard_range", 1));
check(e, g2am_performance_setting(e, "enabled_b", 1));
check(e, g2am_performance_setting(e, "keyboard_b", 1));
check(e, g2am_performance_setting(e, "range_high_a", 59));
check(e, g2am_performance_setting(e, "range_low_b", 60));
```

Performance settings apply at once, without a commit. The names are listed in the header.

## 5. Play it

```c
// Raw MIDI, as the G2 would receive it; channels reach slots by the patch's own settings
const uint8_t note_on[] = {0x90, 60, 100};
check(e, g2am_midi(e, note_on, sizeof note_on, 0));

// Or as the G2's own keyboard plays (an editor's PLAY_NOTE): the selected slot, or the performance's keyboard
// slots. Velocity 0 is the note-off
check(e, g2am_note(e, 60, 0, 0));
```

From the audio thread, the last argument places the event within the next block, in frames. From any other thread
it is ignored and the event lands at the start of the next block.

## 6. Render - if the caller owns the audio device

In the caller's audio callback:

```c
float * out[2] = {left, right};                    // Out 1 and 2, not interleaved
g2am_render(e, NULL, 0, out, 2, frames);          // no inputs: the G2's In 1-4 are silent
```

`frames` is never more than `max_frames`. When the device's rate or block size changes, call `g2am_prepare()` from
the control thread first. `g2am_render()` never blocks and never allocates.

What the patch itself sends by MIDI (NoteSend, CtrlSend, PCSend, Automate and NoteZone modules) is read after each render:

```c
uint8_t bytes[3];
int     offset, length;

while ((length = g2am_midi_out(e, bytes, &offset)) > 0) {
    send(bytes, length, offset);                   // offset: the frame in the block just rendered
}
```

The next render starts a new list. A caller with no use for it need not read it.

An effect with silence going in, whose output has died away, can call `g2am_idle(e, frames)` in place of a render: the
Chorus's, Phaser's and Flanger's LFOs move on by as much, at next to no cost, and the next sound finds them where they
would have been. It returns 0 when the block must be rendered after all: a change is waiting, a note plays, or the
patch holds anything but those three, Mixers, 2-Ins and Outs.

## 6a. Or let the library open the device

For a caller with no real-time audio of its own. The caller's GUI lists the devices and the user chooses:

```c
for (int d = 0; d < g2am_audio_device_count(); d++) {
    int ins = 0, outs = 0;

    g2am_audio_device_channels(d, &ins, &outs);
    printf("%d: %s (%d in, %d out)\n", d, g2am_audio_device_name(d), ins, outs);
}
check(e, g2am_audio_open(e, chosen, 0, 0, 256));   // Out 1 on the device's first output, In 1 on its first input
...
g2am_audio_close(e);
```

While it is open, the library calls `g2am_render()` itself; the caller does not.

MIDI ports stay with the caller (an Electron app has Web MIDI built in): forward whatever arrives to `g2am_midi()`.

## 7. Read what the panel shows

Poll from the control thread, at the panel's own redraw rate:

```c
if (g2am_meters_changed(e)) {
    int left = 0, right = 0;

    if ((g2am_meter(e, 0, "voice", 4, 0, &left) == 0) && (g2am_meter(e, 0, "voice", 4, 1, &right) == 0)) {
        draw_meters(left, right);   // values as the G2 reports them over USB
    }
}

int v = g2am_variation_changed(e, 0);   // a patch picked a variation itself (CtrlSend, program change)

g2am_stats stats;
g2am_get_stats(e, &stats);               // voices per slot, CPU load, overruns
```

## 8. What the engine plays

```c
for (int i = 0; i < g2am_module_count(e); i++) {
    const char * name = g2am_module_name(e, i);
    printf("%s: %s\n", name, g2am_module_status(name));   // "confirmed", "modelled", ...
}
```

A dial's value in its unit, where the engine knows the law, for a host's parameter text or a panel:

```c
char text[32];

if (g2am_param_text("Flanger", 1, 127, text, sizeof(text))) {   // module type, parameter, value 0-127
    puts(text);                                                   // "5.33 ms": Range as the sweep's deepest delay
}
```

It answers 0, and leaves `text` alone, for a dial it has no unit for; so far the Phaser's and Flanger's Rate, the
Flanger's Range and the StChorus's Detune and Amount (added 2026-12-16 for ModAlike). StChorus Detune is the LFO rate
before the per-instance trim (reference §19.2), so two instances may run up to a quarter apart.

`g2am_module_add()` refuses a type the engine does not accept: an unknown name, or one of G2Alike's additions with
`extensions` off. A module that is accepted but `"silent"` or `"missing"` passes no sound, so an editor may want to
grey those out.

## 9. Finish

```c
g2am_destroy(e);   // closes the audio device too, if the library opened it
```

## 9a. Engine options

```c
check(e, g2am_set_economy(e, 1));        // the device's rate below 88.2 kHz: no latency, not the G2's 96 kHz
check(e, g2am_set_fixed_point(e, 1));    // the Phaser, Chorus and Flanger on the G2's 24-bit step
check(e, g2am_set_output_stage(e, 0));   // flat outputs; on (the default) rolls the top off as the G2 does
int frames_late = g2am_latency(e);       // 31 at 44.1/48 kHz (0 with economy), 0 at 88.2/96, 63 at 176.4/192
check(e, g2am_set_offline(e, 1));        // rendering faster than real time: see below
```

**Offline.** In real time a new graph stays silent for a moment while a worker thread clears its state, and some
changes reach the engine through a thread polling every 4 ms; rendered faster than real time, a render can get far
ahead of both, so its first second may be silent and two slots may start a block apart. For a bounce, an export or a
test, set offline before rendering (not while a render is running): then every change sounds from the next block, and
the samples depend only on the calls made, never on how fast the machine is. It makes `g2am_render()` do that work
itself, so leave it off (the default) on a real-time audio thread.

## 10. Tests

`make test` builds `tests/test_g2am.c` against the public header only and runs it: it builds patches, renders
offline and checks what it hears (that a note sounds at its pitch and stops, that MIDI lands at its frame offset,
morph ranges, variations, a performance's split) and that bad arguments are refused with a reason.
