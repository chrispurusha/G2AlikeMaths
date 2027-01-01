/*
 * The G2Alike application.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
// Notes: G2Alike/Docs/code-notes/soundEngine.h.md - "// notes §k" refers there.

#ifndef __SOUND_ENGINE_H__
#define __SOUND_ENGINE_H__

#include "sysIncludes.h"

#ifdef __cplusplus
extern "C" {
#endif
#include "types.h"

// How many engines a process can hold. One in the application; in the plug-in each instance takes
// one, and a performance will one day take four. Unused banks are zero-fill and cost no memory.
// One engine per slot, four per G2 (sound-engine-notes §204): the application has one G2, a plug-in up to 32.
// A build may set it (a multiple of four): zero-fill still counts against Windows' commit charge, ~5 MB per engine
#if defined (SOUND_ENGINE_MAX_ENGINES)
#elif defined (SYNTHLIB_PLUGIN_BUILD)
#define SOUND_ENGINE_MAX_ENGINES    (128)
#else
#define SOUND_ENGINE_MAX_ENGINES    (8)    // two sets, so a change of sound can leave the old one ringing: §244
#endif

// notes §1

// Whether the engine is running and holding the audio device.
bool sound_engine_active(void);

// Whether the engine models this module (the canvas greys out the rest while it runs).
bool sound_engine_models_module(tModule * module);
double sound_engine_chorus_rate_hz(double detune);                                    // StChorus Detune, before the trim
double sound_engine_flanger_depth_ms(double range);                                   // Flanger Range: the sweep's deepest delay
double sound_engine_fltmulti_magnitude(const tParam * p, uint32_t output, double hz); // graphs: 0 LP, 1 BP, 2 HP
double sound_engine_fltvoice_magnitude(const tParam * p, double hz);                  // graphs: no mod inputs

// One line saying what the engine is doing, or why it is silent — "Playing OscB", "Select an OscB
// to play", and so on. The Experimental menu shows this under the toggle, because an engine that is
// on but silent otherwise gives no clue which of the several reasons applies. UI thread only.
const char * sound_engine_status_text(void);

// Why there is no vibrato, in one line: whether the keyboard is sending pressure at all, where that
// has left the morph, and whether the patch actually put an LFO into the graph. Those three failures
// all present as silence but need different fixes. UI thread only.
const char * sound_engine_modulation_text(void);

// Opens the audio device and starts rendering. False if the device would not start, in which case
// nothing is held and the engine stays inactive.
bool sound_engine_start(void);
void sound_engine_stop(void);

// Plug-in host entry points: same preparation as sound_engine_start()/stop(), but the caller owns
// the audio device and drives sound_engine_render() itself. audioOutput.c is not involved.
void sound_engine_start_hosted(double sampleRate);
void sound_engine_stop_hosted(void);

// Pins the random start phase so an offline measurement repeats exactly - tools/morphcheck and
// nothing else. See the comment on the definition.
void sound_engine_set_start_phase_seed(uint32_t seed);

// notes §2
void sound_engine_render_reverb_ir(double deviceRate, uint32_t type, uint32_t timeValue, uint32_t brightValue, float * out, uint32_t frames);

// notes §3
bool sound_engine_meters_dirty(void);

bool sound_engine_module_meter(uint32_t location, uint32_t moduleIndex, uint32_t leg, uint32_t * value);

// The same for a module's LED. Only LFOs publish one today and only index 0; everything else falls
// back to the value the instrument sent.
bool sound_engine_module_led(uint32_t location, uint32_t moduleIndex, uint32_t ledIndex, uint32_t * value);

// The level at one of a module's outputs, in SIGNAL_METER_FINE parts of a step: green to full scale, yellow for the
// 12 dB above it, and SIGNAL_METER_CLIP for a second after a clip.
#define SIGNAL_METER_FINE      (8u)
#define SIGNAL_METER_GREEN     (7u)
#define SIGNAL_METER_YELLOW    (11u)
#define SIGNAL_METER_CLIP      (0x80u)
// False when the engine is off or does not play the module. Metered only while it is being asked for.
bool sound_engine_output_meter(uint32_t location, uint32_t moduleIndex, uint32_t output, uint32_t * value);

void sound_engine_render_chorus(double deviceRate, uint32_t detuneValue, uint32_t amountValue, const float * in, float * out, uint32_t frames);

// Drone mode: on by default, and never changed by the application. Off, sound outliving its envelopes is
// faded out after two seconds and voice 0 stops running at rest - the plug-in's way to save CPU. Any thread.
void sound_engine_set_drone_mode(bool on);
bool sound_engine_drone_mode(void);

// Whether the outputs roll off at the top as the G2's converter and output stage do (on by default).
void sound_engine_set_dac_emulation(bool on);
bool sound_engine_dac_emulation(void);
// sound-engine-notes §227 - the Phaser, Chorus and Flanger store their words on the instrument's 24-bit step (off by default)
void sound_engine_set_fixed_point(bool on);
bool sound_engine_fixed_point(void);

// notes §4
void sound_engine_set_output_level_db(double db);

bool sound_engine_set_morph(uint32_t group, double amount);

// Pitch bend, -1..+1 across the wheel's travel. How many semitones that is comes from the patch's
// own Bend setting, so the engine bends by the same amount the G2 would. Called from the MIDI thread.
// True when the patch morphs from the stick (§26.5), so its snapshot wants rebuilding.
bool sound_engine_pitch_bend(double bend);
void sound_engine_global_wheel(uint32_t wheel, double amount);   // the G2X's: 0 or 1, 0..1

// Where the selected slot's controllers stand, however they were moved
double sound_engine_morph_position(uint32_t group);
double sound_engine_pitch_bend_position(void);
double sound_engine_global_wheel_position(uint32_t wheel);
void sound_engine_midi_variation(uint32_t value);                                                        // controller 70 for the slots the keyboard plays: value / 16 is the variation
uint32_t sound_engine_keyboard_slots(void);                                                              // a bit for each slot the keyboard, and its controllers, play
void sound_engine_midi_cc(uint32_t channel, uint32_t controller, uint32_t value, bool listened);         // §70.13
void sound_engine_midi_note(uint32_t channel, uint32_t note, uint32_t velocity, bool on, bool listened); // §70.13
void sound_engine_midi_notes_off(void);                                                                  // every NoteRcv's gate low, whatever note-off was missed

// sound-engine-notes §250 - what the patch's NoteSend, CtrlSend, PCSend, Automate and NoteZone modules send by MIDI, oldest
// first: the message's length, 0 for none waiting. `frame` is its place in the block sound_engine_render() last filled.
// One thread at a time; unread messages are lost to newer ones in the end.
uint32_t sound_engine_midi_out_next(uint8_t bytes[3], uint32_t * frame);
void sound_engine_midi_out_drop(void);

// notes §5
// velocity: 1-127 with a note-on, the release velocity (0 when unknown) with a note-off.
void sound_engine_note(int32_t note, uint8_t velocity, bool on);

// Whether a voice is sounding this key with its key still down. For poly pressure: in Mono a key
// held underneath the one playing must not move the morph. Any thread; see §15 of the reference.
bool sound_engine_note_sounding(int32_t note);

// How many voices the current patch may sound at once, and how many are audible right now. For the
// status line — the second figure is what tells you whether a chord is being cut short.
uint32_t sound_engine_voice_count(void);
uint32_t sound_engine_voices_sounding(void);

// Worst render load since this was last called, as a percentage of real time — reading it clears the
// peak. Approaching 100 % means the engine is running out of its deadline, which is what crackling
// is; well below it means a crackle is something else.
uint32_t sound_engine_load_percent(void);

void sound_engine_patch_load(uint32_t slot, uint32_t location, double * cyclesPercent, double * memoryPercent); // sound-engine-notes §255
uint32_t sound_engine_patch_voices(uint32_t slot);

// sound-engine-notes §256 - taken up at the next sound_engine_update_from_patch()
void sound_engine_set_voice_limit(uint32_t voices);
uint32_t sound_engine_voice_limit(void);

uint32_t sound_engine_late_blocks(void);   // sound-engine-notes §207
uint32_t sound_engine_stats_epoch(void);

// UI thread. Reads the current selection and publishes a parameter snapshot for the audio thread.
// Cheap enough to call on every redraw, which is what graphics.c does — every parameter change
// forces one, so nothing else needs to poll.
void sound_engine_update_from_patch(void);
// §62.3, §62.5 - a CtrlSend has selected another variation for a slot, or an Automate's controller has come; the next
// update_from_patch() applies it
bool sound_engine_variation_pending(void);
// sound-engine-notes §216 - a performance has been loaded: its slots start together, from the top of the master clock
void sound_engine_start_performance(void);
// sound-engine-notes §215 - called (from the audio thread) when a CtrlSend posts a variation change; the host rebuilds at once
void sound_engine_set_variation_wake(void ( *wake )(void));

// notes §6
const char * sound_engine_debug_text(void);

// Audio thread, real-time context: no locks, no allocation, no logging below this line.
// Fills frameCount frames of interleaved float, channelCount channels wide.
void sound_engine_set_sample_rate(double sampleRate);
// sound-engine-notes §217 - the output pairs the engine renders: the G2's Out 1/2 and 3/4, then its own Out 5/6 .. 15/16
#define SOUND_ENGINE_OUT_PAIRS       (8)
#define SOUND_ENGINE_OUT_CHANNELS    (2 * SOUND_ENGINE_OUT_PAIRS)

void sound_engine_render(float * out, uint32_t frameCount, uint32_t channelCount);

// notes §245, §246 - in place of a render while nothing goes in or comes out: what runs by itself goes on, all else
// rests. false: this patch, or a change on its way, needs rendering. The caller decides that it is silent
bool sound_engine_idle(uint32_t frameCount);

// sound-engine-notes §218 - NaN repairs made by the current engine so far, and the module of the last
uint32_t sound_engine_nan_repairs(int32_t * module);
void sound_engine_test_inject_nan(void);

// §37 - the G2's In 1-4 for the NEXT sound_engine_render() on this thread: one buffer per channel at
// the device rate, frameCount long. Channels past channelCount, and a NULL in, are silence.
#define SOUND_ENGINE_INPUT_CHANNELS    (4)
void sound_engine_set_input(const float *const * in, uint32_t channelCount);

// sound-engine-notes §202 - the voices on a worker thread, the FX pass trailing them on the audio thread. Inline is
// the same pipeline run on one thread, which the threaded one must match sample for sample.
typedef enum {
    eSplitSerial,
    eSplitInline,
    eSplitThreaded
} tSplitMode;

void sound_engine_set_split_mode(uint32_t mode);
bool sound_engine_split_threaded(void);

// sound-engine-notes §230 - rendering faster than real time: a new graph sounds from its first block
void sound_engine_set_offline(bool on);

// sound-engine-notes §208 - the output device's os_workgroup_t, which the voice threads join; NULL withdraws it
void sound_engine_set_audio_workgroup(void * workgroup);

// sound-engine-notes §205 - the graph at the device's rate below 88.2 kHz: half the CPU, not the G2's laws
void sound_engine_set_economy(bool on);
bool sound_engine_economy(void);
bool sound_engine_take_rate_changed(void);

// notes §7
bool sound_engine_attach(void);
void sound_engine_detach(void);

// notes §244 - a change of sound that leaves the old one ringing. Around a load, off the audio thread: begin, and where it
// says true the patch parsed, sound_engine_update_from_patch(), end. slot is the one a patch goes into, -1 for a whole
// performance. False: not running, another slot plays too, or no second engine - load in place.
bool sound_engine_change_begin(int32_t slot, bool offline);
void sound_engine_change_end(void);
void sound_engine_change_tidy(void);    // called now and then: gives up the engines of a sound that has rung out
void sound_engine_change_drop(void);    // nothing rendering: at once
void sound_engine_set_tails(bool on);   // off, the old sound is cut in 5 ms
bool sound_engine_tails(void);

// The current document's index among the engines' owners - for state kept per G2 outside this file (noteStack.c).
uint32_t sound_engine_index(void);

// sound-engine-notes §228 - a plug-in host's tempo, transport and song position for the calling document, before each block
void sound_engine_set_host_clock(bool valid, bool tempoValid, double bpm, bool playing, bool beatValid, double beat);

#ifdef __cplusplus
}
#endif

#endif // __SOUND_ENGINE_H__
