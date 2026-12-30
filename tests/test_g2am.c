/*
 * G2AlikeMaths - test harness.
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

// test_g2am.c - `make test`. Uses the public header only, as a caller would: builds patches through the API,
// renders offline and checks what comes out. Notes: Docs/code-notes/test_g2am.md

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "g2alikemaths.h"

#define RATE      (48000.0)
#define BLOCK     (256)
#define SECONDS(s) ((int)((s) * RATE))

static int sFailures;
static int sChecks;

#define CHECK(cond, ...)                                  \
    do {                                                  \
        sChecks++;                                        \
        if (!(cond)) {                                    \
            sFailures++;                                  \
            printf("  FAIL %s:%d: ", __FILE__, __LINE__); \
            printf(__VA_ARGS__);                          \
            printf("\n");                                 \
        }                                                 \
    } while (0)

// Every build call must succeed; a failure says why
#define OK(e, call)                                                          \
    do {                                                                     \
        int r_ = (call);                                                     \
        CHECK(r_ == 0, "%s -> %d: %s", #call, r_, g2am_last_error(e));        \
    } while (0)

#define REFUSED(e, call)                                                     \
    do {                                                                     \
        int r_ = (call);                                                     \
        CHECK(r_ < 0, "%s was accepted", #call);                             \
        CHECK((r_ >= 0) || (g2am_last_error(e)[0] != '\0'), "%s gave no reason", #call); \
    } while (0)

static g2am_engine * make_engine(int extensions) {
    g2am_config config = {G2AM_API_VERSION, RATE, BLOCK, extensions};
    g2am_engine * e    = g2am_create(&config);

    CHECK(e != NULL, "g2am_create: %s", g2am_last_error(NULL));
    OK(e, g2am_set_offline(e, 1));   // every test renders faster than real time
    return e;
}

// Renders `frames` of Out 1 into buf (Out 2 discarded), in device-sized blocks
static void render(g2am_engine * e, float * buf, int frames) {
    float right[BLOCK];

    for (int done = 0; done < frames; done += BLOCK) {
        int     n      = (frames - done < BLOCK) ? (frames - done) : BLOCK;
        float * out[2] = {buf + done, right};

        g2am_render(e, NULL, 0, out, 2, n);
    }
}

static double rms(const float * buf, int frames) {
    double sum = 0.0;

    for (int i = 0; i < frames; i++) {
        sum += (double)buf[i] * buf[i];
    }
    return (frames > 0) ? sqrt(sum / frames) : 0.0;
}

// Fundamental from rising zero crossings, timed to a fraction of a sample, first to last over the window.
// A saw or pulse crosses rising once a cycle; the autocorrelation tried first lost cents at short lags.
static double pitch_hz(const float * buf, int frames) {
    double mean  = 0.0;
    double first = -1.0;
    double last  = -1.0;
    int    count = 0;

    for (int i = 0; i < frames; i++) {
        mean += buf[i];
    }
    mean /= (frames > 0) ? frames : 1;

    for (int i = 1; i < frames; i++) {
        double a = buf[i - 1] - mean;
        double b = buf[i] - mean;

        if ((a < 0.0) && (b >= 0.0)) {
            double at = (double)(i - 1) + (a / (a - b));

            if (first < 0.0) {
                first = at;
            } else {
                count++;
            }
            last = at;
        }
    }

    return (count > 0) ? (RATE * count / (last - first)) : 0.0;
}

static double cents(double hz, double want) {
    return (hz > 0.0) ? (1200.0 * log2(hz / want)) : 9999.0;
}

// Keyboard -> EnvADSR gate, OscB -> EnvADSR -> 2-Out L and R: the voice from Docs/api.md
static void build_voice(g2am_engine * e, int slot) {
    OK(e, g2am_clear(e, slot));
    OK(e, g2am_module_add(e, slot, "voice", 1, "Keyboard"));
    OK(e, g2am_module_add(e, slot, "voice", 2, "OscB"));
    OK(e, g2am_module_add(e, slot, "voice", 3, "EnvADSR"));
    OK(e, g2am_module_add(e, slot, "voice", 4, "2-Out"));
    OK(e, g2am_cable_add(e, slot, "voice", 1, 1, 1, 3, 1));   // Keyboard Gate -> EnvADSR Gate
    OK(e, g2am_cable_add(e, slot, "voice", 2, 0, 1, 3, 0));   // OscB Out      -> EnvADSR In
    OK(e, g2am_cable_add(e, slot, "voice", 3, 1, 1, 4, 0));   // EnvADSR Out   -> 2-Out L
    OK(e, g2am_cable_add(e, slot, "voice", 3, 1, 1, 4, 1));   // EnvADSR Out   -> 2-Out R
}

// Plays `note` for `held` seconds after `settle`, and gives the pitch heard over the held part
static double play_pitch(g2am_engine * e, int note, double * level) {
    int     frames = SECONDS(0.5);
    float * buf    = calloc((size_t)frames, sizeof(float));

    g2am_note(e, note, 100, 0);
    render(e, buf, frames);
    g2am_note(e, note, 0, 0);

    double hz = pitch_hz(buf + SECONDS(0.2), SECONDS(0.25));

    if (level != NULL) {
        *level = rms(buf + SECONDS(0.2), SECONDS(0.25));
    }
    float tail[BLOCK * 4];

    for (int i = 0; i < SECONDS(3.0) / (BLOCK * 4); i++) {   // let the release finish
        render(e, tail, BLOCK * 4);
    }
    free(buf);
    return hz;
}

// ---- The tests ---------------------------------------------------------------------------------------------------

static void test_lifetime(void) {
    printf("lifetime\n");
    g2am_config bad = {G2AM_API_VERSION + 1, RATE, BLOCK, 0};

    CHECK(g2am_create(&bad) == NULL, "a wrong api_version was accepted");
    CHECK(strstr(g2am_last_error(NULL), "version") != NULL, "no reason for the version refusal");
    CHECK(strstr(g2am_version(), "G2AlikeMaths") != NULL, "version string: %s", g2am_version());

    g2am_engine * e[3];

    for (int i = 0; i < 3; i++) {
        e[i] = make_engine(0);
    }

    for (int i = 0; i < 3; i++) {
        g2am_destroy(e[i]);
    }
}

static void test_silence(void) {
    printf("an empty engine is silent\n");
    g2am_engine * e   = make_engine(0);
    float *       buf = calloc((size_t)SECONDS(0.5), sizeof(float));

    g2am_note(e, 60, 100, 0);
    render(e, buf, SECONDS(0.5));
    CHECK(rms(buf, SECONDS(0.5)) == 0.0, "rms %g from no patch", rms(buf, SECONDS(0.5)));
    free(buf);
    g2am_destroy(e);
}

static void test_refusals(void) {
    printf("refusals\n");
    g2am_engine * e = make_engine(0);

    build_voice(e, 0);
    REFUSED(e, g2am_module_add(e, 4, "voice", 5, "OscB"));          // slot
    REFUSED(e, g2am_module_add(e, 0, "middle", 5, "OscB"));         // area
    REFUSED(e, g2am_module_add(e, 0, "voice", 0, "OscB"));          // index
    REFUSED(e, g2am_module_add(e, 0, "voice", 2, "OscB"));          // taken
    REFUSED(e, g2am_module_add(e, 0, "voice", 5, "OscZ"));          // unknown type
    REFUSED(e, g2am_module_add(e, 0, "voice", 5, "Sampler"));       // an extension, extensions off
    REFUSED(e, g2am_module_add(e, 0, "settings", 5, "OscB"));       // settings hold no modules
    REFUSED(e, g2am_cable_add(e, 0, "voice", 2, 7, 1, 3, 0));       // OscB has one output
    REFUSED(e, g2am_cable_add(e, 0, "voice", 2, 0, 1, 9, 0));       // no module 9
    REFUSED(e, g2am_param_set(e, 0, "voice", 2, 99, 0, 64));        // parameter
    REFUSED(e, g2am_param_set(e, 0, "voice", 2, 0, 10, 64));        // variation 10
    REFUSED(e, g2am_param_set(e, 0, "voice", 2, 0, 0, 128));        // value
    REFUSED(e, g2am_param_set(e, 0, "settings", 8, 0, 0, 64));      // settings modules are 1-7
    REFUSED(e, g2am_morph_range(e, 0, "voice", 2, 0, 0, 8, 12));    // group
    REFUSED(e, g2am_morph_range(e, 0, "voice", 2, 0, 0, 0, 256));   // range
    REFUSED(e, g2am_module_uprate(e, 0, "voice", 2, 2));
    REFUSED(e, g2am_patch_setting(e, 0, "variation", 10));          // a patch plays 0-9
    REFUSED(e, g2am_patch_setting(e, 0, "voices", 0));
    REFUSED(e, g2am_patch_setting(e, 0, "colour", 1));
    REFUSED(e, g2am_performance_setting(e, "range_low_e", 1));
    REFUSED(e, g2am_performance_setting(e, "clock_bpm", 300));
    const uint8_t sysex[] = {0xF0, 0x7E, 0xF7};

    REFUSED(e, g2am_midi(e, sysex, sizeof sysex, 0));
    OK(e, g2am_param_set(e, 0, "voice", 2, 0, 9, 64));              // the Mutator's variation is addressable
    OK(e, g2am_module_add(e, 0, "voice", 5, "Eq3Band"));            // an alias
    OK(e, g2am_commit(e));
    g2am_destroy(e);

    g2am_engine * x = make_engine(1);

    OK(x, g2am_module_add(x, 0, "voice", 5, "Sampler"));            // extensions on
    g2am_destroy(x);
}

static void test_note(void) {
    printf("a note sounds, at its pitch, and stops\n");
    g2am_engine * e = make_engine(0);

    build_voice(e, 0);
    OK(e, g2am_commit(e));

    double level = 0.0;
    double hz    = play_pitch(e, 69, &level);

    CHECK(level > 0.01, "A4 level %g", level);
    CHECK(fabs(cents(hz, 440.0)) < 5.0, "A4 at %.2f Hz (%.1f cents)", hz, cents(hz, 440.0));

    hz = play_pitch(e, 57, NULL);
    CHECK(fabs(cents(hz, 220.0)) < 5.0, "A3 at %.2f Hz", hz);

    float after[BLOCK];

    render(e, after, BLOCK);
    CHECK(rms(after, BLOCK) < 1e-4, "still sounding after release: rms %g", rms(after, BLOCK));
    g2am_destroy(e);
}

static void test_midi_and_offset(void) {
    printf("MIDI on the slot's channel, placed within the block\n");
    g2am_engine * e = make_engine(0);

    build_voice(e, 0);
    OK(e, g2am_commit(e));

    float         buf[BLOCK];
    float         right[BLOCK];
    float *       out[2] = {buf, right};
    const uint8_t on[]   = {0x90, 69, 100};   // channel 1: slot A's

    OK(e, g2am_midi(e, on, sizeof on, 100));
    g2am_render(e, NULL, 0, out, 2, BLOCK);
    CHECK(rms(buf, 100) == 0.0, "sound before the note's offset: rms %g", rms(buf, 100));

    float * more = calloc((size_t)SECONDS(0.3), sizeof(float));

    render(e, more, SECONDS(0.3));
    CHECK(rms(more, SECONDS(0.3)) > 0.01, "the MIDI note is silent");

    const uint8_t off[] = {0x80, 69, 0};

    OK(e, g2am_midi(e, off, sizeof off, 0));
    free(more);
    g2am_destroy(e);
}

static void test_morph_range(void) {
    printf("a morph range moves a parameter as its knob turns, in Knob mode only\n");
    g2am_engine * e = make_engine(0);

    build_voice(e, 0);
    // OscB Coarse (parameter 0) up 12 units under morph group 7 (the eighth knob), in variation 0
    OK(e, g2am_morph_range(e, 0, "voice", 2, 0, 0, 7, 12));
    OK(e, g2am_commit(e));
    double hz = play_pitch(e, 69, NULL);

    CHECK(fabs(cents(hz, 440.0)) < 5.0, "knob at 0: %.2f Hz, want 440", hz);

    OK(e, g2am_param_set(e, 0, "settings", 1, 7, 0, 127));   // the eighth knob, full - but the group follows G.Wh2
    OK(e, g2am_commit(e));
    hz = play_pitch(e, 69, NULL);
    CHECK(fabs(cents(hz, 440.0)) < 5.0, "knob at 127 with the group on its controller: %.2f Hz, want 440", hz);

    OK(e, g2am_param_set(e, 0, "settings", 1, 8 + 7, 0, 0));  // the group's mode: Knob
    OK(e, g2am_commit(e));
    hz = play_pitch(e, 69, NULL);
    CHECK(fabs(cents(hz, 880.0)) < 5.0, "knob at 127 in Knob mode: %.2f Hz, want 880", hz);

    OK(e, g2am_param_set(e, 0, "settings", 1, 7, 0, 64));    // half way: up six semitones
    OK(e, g2am_commit(e));
    hz = play_pitch(e, 69, NULL);
    CHECK(fabs(cents(hz, 440.0 * pow(2.0, 6.0 / 12.0))) < 15.0, "knob at 64 in Knob mode: %.2f Hz, want ~622", hz);
    g2am_destroy(e);
}

static void test_variations(void) {
    printf("variations hold their own values, settings included\n");
    g2am_engine * e = make_engine(0);

    build_voice(e, 0);
    OK(e, g2am_param_set(e, 0, "voice", 2, 0, 1, 76));        // Coarse +12 in variation 1 only
    OK(e, g2am_commit(e));
    CHECK(fabs(cents(play_pitch(e, 69, NULL), 440.0)) < 5.0, "variation 0 moved");

    OK(e, g2am_patch_setting(e, 0, "variation", 1));
    OK(e, g2am_commit(e));
    double hz = play_pitch(e, 69, NULL);

    CHECK(fabs(cents(hz, 880.0)) < 5.0, "variation 1: %.2f Hz, want 880", hz);
    CHECK(g2am_variation_changed(e, 0) == -1, "a variation the caller chose was reported as the patch's own");

    // The Mutator's variation 9 plays too: Coarse +24 there only
    OK(e, g2am_param_set(e, 0, "voice", 2, 0, 9, 88));
    OK(e, g2am_patch_setting(e, 0, "variation", 9));
    OK(e, g2am_commit(e));
    hz = play_pitch(e, 69, NULL);
    CHECK(fabs(cents(hz, 1760.0)) < 5.0, "variation 9: %.2f Hz, want 1760", hz);
    OK(e, g2am_patch_setting(e, 0, "variation", 1));
    OK(e, g2am_commit(e));

    // Patch volume (settings module 2, parameter 0) at 0 in variation 1: silent there
    OK(e, g2am_param_set(e, 0, "settings", 2, 0, 1, 0));
    OK(e, g2am_commit(e));
    double level = 1.0;

    play_pitch(e, 69, &level);
    CHECK(level < 1e-3, "patch volume 0 in variation 1 still plays at %g", level);
    g2am_destroy(e);
}

static void test_performance(void) {
    printf("a performance splits the keyboard across slots\n");
    g2am_engine * e = make_engine(0);

    build_voice(e, 0);
    build_voice(e, 1);
    OK(e, g2am_param_set(e, 1, "voice", 2, 0, 0, 76));        // slot B an octave up
    OK(e, g2am_commit(e));

    OK(e, g2am_performance_setting(e, "mode", 1));
    OK(e, g2am_performance_setting(e, "keyboard_range", 1));
    OK(e, g2am_performance_setting(e, "enabled_b", 1));
    OK(e, g2am_performance_setting(e, "keyboard_b", 1));
    OK(e, g2am_performance_setting(e, "range_high_a", 59));
    OK(e, g2am_performance_setting(e, "range_low_b", 60));
    OK(e, g2am_commit(e));

    double hz = play_pitch(e, 57, NULL);                       // A3, slot A's half: 220

    CHECK(fabs(cents(hz, 220.0)) < 5.0, "A3 in slot A: %.2f Hz, want 220", hz);
    hz = play_pitch(e, 69, NULL);                              // A4, slot B's half: up an octave, 880
    CHECK(fabs(cents(hz, 880.0)) < 5.0, "A4 in slot B: %.2f Hz, want 880", hz);

    g2am_stats stats;

    OK(e, g2am_get_stats(e, &stats));
    CHECK(stats.voices_allowed[0] >= 1, "slot A allows %d voices", stats.voices_allowed[0]);
    g2am_destroy(e);
}

// Renders with a 440 Hz sine of amplitude 0.25 on In 1 and In 2; Out 1 into buf
static void render_with_input(g2am_engine * e, float * buf, int frames) {
    float right[BLOCK];
    float sine[BLOCK];
    static long phase;

    for (int done = 0; done < frames; done += BLOCK) {
        int           n      = (frames - done < BLOCK) ? (frames - done) : BLOCK;
        float *       out[2] = {buf + done, right};
        const float * in[2]  = {sine, sine};

        for (int i = 0; i < n; i++, phase++) {
            sine[i] = 0.25f * (float)sin(2.0 * M_PI * 440.0 * (double)phase / RATE);
        }
        g2am_render(e, in, 2, out, 2, n);
    }
}

static void test_fx_input(void) {
    printf("the G2's In 1/2 through the FX area\n");
    g2am_engine * e      = make_engine(0);
    int           frames = SECONDS(1.0);
    float *       buf    = calloc((size_t)frames, sizeof(float));

    OK(e, g2am_module_add(e, 0, "fx", 1, "2-In"));
    OK(e, g2am_module_add(e, 0, "fx", 3, "2-Out"));
    OK(e, g2am_cable_add(e, 0, "fx", 1, 0, 1, 3, 0));
    OK(e, g2am_cable_add(e, 0, "fx", 1, 1, 1, 3, 1));

    double gain[4] = {0};

    for (int pad = 0; pad < 4; pad++) {
        OK(e, g2am_param_set(e, 0, "fx", 1, 2, 0, pad));
        OK(e, g2am_commit(e));
        render_with_input(e, buf, frames);
        gain[pad] = rms(buf + SECONDS(0.5), SECONDS(0.5)) / (0.25 / sqrt(2.0));
        printf("  2-In Pad %d: gain %.3f (%+.1f dB)\n", pad, gain[pad], 20.0 * log10(gain[pad] + 1e-12));
    }

    CHECK(gain[0] > 0.1, "the input does not reach the output: gain %g", gain[0]);

    // A Phaser between them: the input changes
    OK(e, g2am_module_add(e, 0, "fx", 2, "Phaser"));
    OK(e, g2am_cable_remove(e, 0, "fx", 1, 0, 1, 3, 0));
    OK(e, g2am_cable_add(e, 0, "fx", 1, 0, 1, 2, 0));
    OK(e, g2am_cable_add(e, 0, "fx", 2, 0, 1, 3, 0));
    OK(e, g2am_param_set(e, 0, "fx", 2, 2, 0, 100));   // FB
    OK(e, g2am_commit(e));
    render_with_input(e, buf, frames);

    double lo = 1e9, hi = 0.0;

    for (int w = 0; w < 10; w++) {
        double r = rms(buf + SECONDS(0.5) + (w * SECONDS(0.05)), SECONDS(0.05));

        lo = (r < lo) ? r : lo;
        hi = (r > hi) ? r : hi;
    }
    printf("  Phaser: level over 0.5 s from %.4f to %.4f\n", lo, hi);
    CHECK(hi > 0.01, "the Phaser passes nothing");
    free(buf);
    g2am_destroy(e);
}

// Offline, a new graph and a change of economy sound from the very next block: nothing waits on a thread
static void test_offline(void) {
    printf("offline rendering\n");
    g2am_engine * e = make_engine(0);   // offline already
    float         buf[BLOCK];

    REFUSED(e, g2am_set_offline(e, 2));
    OK(e, g2am_module_add(e, 0, "fx", 1, "2-In"));
    OK(e, g2am_module_add(e, 0, "fx", 3, "2-Out"));
    OK(e, g2am_param_set(e, 0, "fx", 1, 2, 0, 0));
    OK(e, g2am_cable_add(e, 0, "fx", 1, 0, 1, 3, 0));
    OK(e, g2am_commit(e));
    render_with_input(e, buf, BLOCK);
    CHECK(rms(buf, BLOCK) > 0.01, "the first graph's first block is silent");

    for (int pass = 0; pass < 20; pass++) {   // a new graph each time: in real time each starts silent
        if (pass % 2 == 0) {   // a Phaser between them
            OK(e, g2am_module_add(e, 0, "fx", 2, "Phaser"));
            OK(e, g2am_cable_remove(e, 0, "fx", 1, 0, 1, 3, 0));
            OK(e, g2am_cable_add(e, 0, "fx", 1, 0, 1, 2, 0));
            OK(e, g2am_cable_add(e, 0, "fx", 2, 0, 1, 3, 0));
        } else {               // and out again, its cables with it
            OK(e, g2am_module_remove(e, 0, "fx", 2));
            OK(e, g2am_cable_add(e, 0, "fx", 1, 0, 1, 3, 0));
        }
        OK(e, g2am_commit(e));
        render_with_input(e, buf, BLOCK);
        CHECK(rms(buf, BLOCK) > 0.001, "pass %d: a new graph's first block is silent", pass);
    }

    OK(e, g2am_set_economy(e, 1));
    render_with_input(e, buf, BLOCK);   // the block the change of rate is made in
    render_with_input(e, buf, BLOCK);
    CHECK(rms(buf, BLOCK) > 0.001, "economy on: the block after the change is silent");
    g2am_destroy(e);

    // In real time a new graph's reset goes to the slot's worker; destroying the engine straight after must wait
    // for it, or the worker reads the freed document (a crash, once the worker was late enough)
    for (int round = 0; round < 8; round++) {
        e = make_engine(0);
        OK(e, g2am_set_offline(e, 0));
        OK(e, g2am_module_add(e, 0, "fx", 1, "2-In"));
        OK(e, g2am_module_add(e, 0, "fx", 3, "2-Out"));
        OK(e, g2am_cable_add(e, 0, "fx", 1, 0, 1, 3, 0));
        OK(e, g2am_commit(e));
        render_with_input(e, buf, BLOCK);
        OK(e, g2am_module_add(e, 0, "fx", 2, "Phaser"));
        OK(e, g2am_cable_remove(e, 0, "fx", 1, 0, 1, 3, 0));
        OK(e, g2am_cable_add(e, 0, "fx", 1, 0, 1, 2, 0));
        OK(e, g2am_cable_add(e, 0, "fx", 2, 0, 1, 3, 0));
        OK(e, g2am_commit(e));
        render_with_input(e, buf, BLOCK);   // hands the reset to the worker
        g2am_destroy(e);
    }
}

static void test_latency(void) {
    printf("latency, as reported and as measured\n");
    double rates[] = {44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0, 44100.0, 48000.0, 192000.0};

    for (int r = 0; r < 9; r++) {   // the last three with economy on
        g2am_config   c = {G2AM_API_VERSION, rates[r], BLOCK, 0};
        g2am_engine * e = g2am_create(&c);
        float         l[BLOCK], rr[BLOCK], in[BLOCK];
        float *       out[2] = {l, rr};
        const float * ins[2] = {in, in};
        long          k = 0, at = -1;
        double        best = 0.0;

        OK(e, g2am_set_offline(e, 1));   // the change of rate below is made in the first block, not by a thread
        OK(e, g2am_module_add(e, 0, "fx", 1, "2-In"));
        OK(e, g2am_module_add(e, 0, "fx", 3, "2-Out"));
        OK(e, g2am_param_set(e, 0, "fx", 1, 2, 0, 0));
        OK(e, g2am_cable_add(e, 0, "fx", 1, 0, 1, 3, 0));
        OK(e, g2am_set_economy(e, (r >= 6) ? 1 : 0));
        OK(e, g2am_commit(e));

        for (int b = 0; b < 60; b++) {
            for (int i = 0; i < BLOCK; i++, k++) {
                in[i] = (k == 5000) ? 1.0f : 0.0f;
            }
            g2am_render(e, ins, 2, out, 2, BLOCK);

            for (int i = 0; i < BLOCK; i++) {
                if (fabs(l[i]) > best) {
                    best = fabs(l[i]);
                    at   = ((long)b * BLOCK) + i - 5000;
                }
            }
        }

        CHECK(at == g2am_latency(e), "%.0f Hz%s: measured %ld, reported %d", rates[r], (r >= 6) ? " economy" : "", at, g2am_latency(e));
        g2am_destroy(e);
    }
}

// Mean |L - R| over a take, with In 1/2 carrying the same sine
static double side_difference(g2am_engine * e) {
    int     frames = SECONDS(0.5);
    float * left   = calloc((size_t)(frames + BLOCK), sizeof(float));   // the last whole block runs past frames
    float * right  = calloc((size_t)(frames + BLOCK), sizeof(float));
    float   sine[BLOCK];
    static long phase;
    double  sum = 0.0;

    for (int done = 0; done < frames; done += BLOCK) {
        float *       out[2] = {left + done, right + done};
        const float * in[2]  = {sine, sine};

        for (int i = 0; i < BLOCK; i++, phase++) {
            sine[i] = 0.25f * (float)sin(2.0 * M_PI * 440.0 * (double)phase / RATE);
        }
        g2am_render(e, in, 2, out, 2, BLOCK);
    }

    for (int i = frames / 2; i < frames; i++) {
        sum += fabs((double)left[i] - right[i]);
    }
    free(left);
    free(right);
    return sum / (frames / 2);
}

static void test_lfo_link(const char * type) {
    printf("LFO link: two slots' %ss a set distance apart\n", type);
    g2am_engine * e = make_engine(1);

    for (int slot = 0; slot < 2; slot++) {   // slot A the left, slot B the right
        OK(e, g2am_module_add(e, slot, "fx", 1, "2-In"));
        OK(e, g2am_param_set(e, slot, "fx", 1, 2, 0, 0));
        OK(e, g2am_module_add(e, slot, "fx", 2, type));
        OK(e, g2am_module_add(e, slot, "fx", 3, "2-Out"));
        OK(e, g2am_cable_add(e, slot, "fx", 1, slot, 1, 2, 0));
        OK(e, g2am_cable_add(e, slot, "fx", 2, 0, 1, 3, slot));
    }
    OK(e, g2am_performance_setting(e, "enabled_b", 1));
    OK(e, g2am_commit(e));

    REFUSED(e, g2am_lfo_link(e, 1, "fx", 1, 0, 0.5));   // a 2-In has no LFO
    double same = side_difference(e);

    printf("  in step: L-R %.5f\n", same);
    CHECK(same < 1e-6, "two slots' %ss start apart: %g", type, same);

    for (int i = 0; i < 3; i++) {
        OK(e, g2am_lfo_link(e, 1, "fx", 2, 0, 0.5));
    }
    double apart = side_difference(e);

    printf("  half a cycle apart: L-R %.5f\n", apart);
    CHECK(apart > 0.01, "the link moved nothing: %g", apart);

    for (int i = 0; i < 3; i++) {
        OK(e, g2am_lfo_link(e, 1, "fx", 2, 0, 0.0));
    }
    double back = side_difference(e);

    printf("  back in step: L-R %.5f\n", back);
    CHECK(back < (apart / 10.0), "offset 0 left them apart: %g", back);
    g2am_destroy(e);

    g2am_engine * plain = make_engine(0);

    OK(plain, g2am_module_add(plain, 0, "fx", 2, "Flanger"));
    OK(plain, g2am_module_add(plain, 1, "fx", 2, "Flanger"));
    REFUSED(plain, g2am_lfo_link(plain, 1, "fx", 2, 0, 0.5));   // extensions off
    g2am_destroy(plain);
}

// Mean level, dB, of Out 1 with a 15 kHz sine (amplitude 0.25) on In 1/2
static double level_at(g2am_engine * e, double hz, int noise) {
    float  l[BLOCK], r[BLOCK], in[BLOCK];
    float * out[2] = {l, r};
    const float * ins[2] = {in, in};
    double so = 0.0, si = 0.0;
    long   k = 0;

    srand(1);

    for (int b = 0; b < 300; b++) {
        for (int i = 0; i < BLOCK; i++, k++) {
            in[i] = noise ? 0.25f * ((2.0f * rand() / (float)RAND_MAX) - 1.0f) : 0.25f * (float)sin(2.0 * M_PI * hz * (double)k / RATE);
        }
        g2am_render(e, ins, 2, out, 2, BLOCK);

        if (b >= 100) {
            for (int i = 0; i < BLOCK; i++) {
                so += (double)l[i] * l[i];
                si += (double)in[i] * in[i];
            }
        }
    }

    return 10.0 * log10(so / si);
}

static void test_output_stage_and_fixed(void) {
    printf("the G2's output stage, and fixed point\n");
    g2am_engine * e = make_engine(0);

    OK(e, g2am_module_add(e, 0, "fx", 1, "2-In"));
    OK(e, g2am_module_add(e, 0, "fx", 2, "Phaser"));
    OK(e, g2am_module_add(e, 0, "fx", 3, "2-Out"));
    OK(e, g2am_param_set(e, 0, "fx", 1, 2, 0, 0));
    OK(e, g2am_cable_add(e, 0, "fx", 1, 0, 1, 3, 0));
    OK(e, g2am_commit(e));

    double on15  = level_at(e, 15000.0, 0) - level_at(e, 440.0, 0);

    OK(e, g2am_set_output_stage(e, 0));
    double off15 = level_at(e, 15000.0, 0) - level_at(e, 440.0, 0);

    printf("  15 kHz against 440 Hz: output stage on %+.2f dB, off %+.2f dB\n", on15, off15);
    CHECK((on15 < off15 - 0.2) && (fabs(off15) < 0.1), "output stage: on %+.2f, off %+.2f", on15, off15);

    // Two engines, identical but for fixed point, the same noise through a Phaser with its feedback up: they
    // differ by the 24-bit step's noise, nowhere near a change of sound
    g2am_engine * twin[2];
    double        diff = 0.0, sig = 0.0;

    for (int t = 0; t < 2; t++) {
        twin[t] = make_engine(0);
        OK(twin[t], g2am_module_add(twin[t], 0, "fx", 1, "2-In"));
        OK(twin[t], g2am_module_add(twin[t], 0, "fx", 2, "Phaser"));
        OK(twin[t], g2am_module_add(twin[t], 0, "fx", 3, "2-Out"));
        OK(twin[t], g2am_param_set(twin[t], 0, "fx", 1, 2, 0, 0));
        OK(twin[t], g2am_param_set(twin[t], 0, "fx", 2, 2, 0, 120));
        OK(twin[t], g2am_cable_add(twin[t], 0, "fx", 1, 0, 1, 2, 0));
        OK(twin[t], g2am_cable_add(twin[t], 0, "fx", 2, 0, 1, 3, 0));
        OK(twin[t], g2am_set_fixed_point(twin[t], t));
        OK(twin[t], g2am_commit(twin[t]));
    }
    srand(1);

    for (int b = 0; b < 300; b++) {
        float         in[BLOCK], out0[BLOCK], out1[BLOCK], spare[BLOCK];
        const float * ins[2] = {in, in};
        float *       o0[2]  = {out0, spare};
        float *       o1[2]  = {out1, spare};

        for (int i = 0; i < BLOCK; i++) {
            in[i] = 0.25f * ((2.0f * rand() / (float)RAND_MAX) - 1.0f);
        }
        g2am_render(twin[0], ins, 2, o0, 2, BLOCK);
        g2am_render(twin[1], ins, 2, o1, 2, BLOCK);

        for (int i = 0; (b >= 100) && (i < BLOCK); i++) {
            diff += (double)(out1[i] - out0[i]) * (out1[i] - out0[i]);
            sig  += (double)out0[i] * out0[i];
        }
    }
    double below = 10.0 * log10(sig / (diff + 1e-30));

    printf("  Phaser on noise, fixed against floating: the difference is %.1f dB below the signal\n", below);
    CHECK((below > 80.0) && (diff > 0.0), "fixed point: difference %.1f dB below the signal", below);
    g2am_destroy(twin[0]);
    g2am_destroy(twin[1]);
    REFUSED(e, g2am_set_fixed_point(e, 2));
    g2am_destroy(e);
}

static void test_module_list(void) {
    printf("the module list and verdicts\n");
    g2am_engine * e = make_engine(0);
    int           n = g2am_module_count(e);

    CHECK(n >= 160, "only %d module types", n);

    for (int i = 0; i < n; i++) {
        const char * name = g2am_module_name(e, i);

        CHECK((name != NULL) && (g2am_module_status(name) != NULL), "type %d (%s) has no status", i, name);
        CHECK((name == NULL) || (strcmp(name, "Sampler") != 0), "the Sampler listed with extensions off");
    }

    CHECK(strcmp(g2am_module_status("OscB"), "confirmed") == 0, "OscB is %s", g2am_module_status("OscB"));
    CHECK(g2am_module_status("OscZ") == NULL, "an unknown type has a status");

    {   // dial text in units, at the reference's own values (§19.2, §19.3, §70.2)
        char t[32] = "";

        CHECK(g2am_param_text("StChorus", 0, 127, t, sizeof(t)) && (strcmp(t, "1.45 Hz") == 0), "Chorus Detune 127 is %s", t);
        CHECK(g2am_param_text("StChorus", 1, 127, t, sizeof(t)) && (strcmp(t, "100 %") == 0), "Chorus Amount 127 is %s", t);
        CHECK(g2am_param_text("Flanger", 0, 127, t, sizeof(t)) && (strcmp(t, "2.91 Hz") == 0), "Flanger Rate 127 is %s", t);
        CHECK(g2am_param_text("Flanger", 1, 0, t, sizeof(t)) && (strcmp(t, "0.78 ms") == 0), "Flanger Range 0 is %s", t);
        CHECK(g2am_param_text("Flanger", 1, 127, t, sizeof(t)) && (strcmp(t, "5.33 ms") == 0), "Flanger Range 127 is %s", t);
        CHECK(g2am_param_text("Phaser", 1, 0, t, sizeof(t)) && (strcmp(t, "0.046 Hz") == 0), "Phaser Rate 0 is %s", t);
        CHECK(!g2am_param_text("Flanger", 2, 64, t, sizeof(t)), "Flanger Feedback has a unit");
        CHECK(!g2am_param_text("OscZ", 0, 64, t, sizeof(t)), "an unknown type has a unit");
    }
    g2am_destroy(e);
}

// g2am_idle(): a copy that rested through a silence plays what follows as one that was rendered all through it
static void idle_part(g2am_engine * e, float * out[2], int from, int to, int tone, int idle, int * idled) {
    for (int at = from; at < to; at += BLOCK) {
        float         in[BLOCK];
        const float * jack[2] = {in, in};
        float *       to_[2]  = {out[0] + at, out[1] + at};

        for (int i = 0; i < BLOCK; i++) {
            in[i] = tone ? (float)(0.25 * sin(2.0 * M_PI * 440.0 * (at + i) / RATE)) : 0.0f;
        }

        if (idle && g2am_idle(e, BLOCK)) {
            memset(to_[0], 0, sizeof(in));
            memset(to_[1], 0, sizeof(in));
            (*idled)++;
        } else {
            g2am_render(e, jack, 2, to_, 2, BLOCK);
        }
    }
}

static void test_idle(const char * type) {
    printf("idle: a resting %s keeps its place\n", type);
    int     part = 200 * BLOCK, total = 6 * part, idled = 0;
    float * buf[2][2];

    for (int rest = 0; rest < 2; rest++) {
        g2am_engine * e = make_engine(0);

        buf[rest][0] = calloc((size_t)total, sizeof(float));
        buf[rest][1] = calloc((size_t)total, sizeof(float));
        OK(e, g2am_module_add(e, 0, "fx", 1, "2-In"));
        OK(e, g2am_module_add(e, 0, "fx", 2, type));
        OK(e, g2am_module_add(e, 0, "fx", 3, "2-Out"));
        OK(e, g2am_cable_add(e, 0, "fx", 1, 0, 1, 2, 0));
        OK(e, g2am_cable_add(e, 0, "fx", 2, 0, 1, 3, 0));
        OK(e, g2am_commit(e));
        idle_part(e, buf[rest], 0, part, 1, 0, &idled);
        idle_part(e, buf[rest], part, 2 * part, 0, 0, &idled);
        idle_part(e, buf[rest], 2 * part, 5 * part, 0, rest, &idled);
        idle_part(e, buf[rest], 5 * part, total, 1, 0, &idled);

        if (rest) {   // a note, or a module with a life of its own, is not to be left out
            uint8_t on[3] = {0x90, 60, 100};

            g2am_midi(e, on, 3, 0);
            CHECK(g2am_idle(e, BLOCK) == 0, "idled past a waiting note");
        }
        g2am_destroy(e);
    }

    double apart = 0.0, loud = 0.0;

    for (int i = 5 * part; i < total; i++) {
        apart = fmax(apart, fabs(buf[0][0][i] - buf[1][0][i]));
        loud  = fmax(loud, fabs(buf[0][0][i]));
    }

    printf("  %d of 600 blocks rested; after them %.3g apart, peak %.3f\n", idled, apart, loud);
    CHECK(idled == 600, "only %d blocks rested", idled);
    CHECK((loud > 0.05) && (apart < 1e-6), "%s out of place by %g", type, apart);

    for (int i = 0; i < 4; i++) {
        free(buf[i / 2][i % 2]);
    }
}

// ---- MIDI from the patch ----

typedef struct {
    uint8_t bytes[3];
    int     length;
    int     at;        // frames from the start of the run
} tSent;
#define SENT_MAX    (256)

// Renders `frames`, keeping what the patch sends; returns how many messages
static int render_sent(g2am_engine * e, int frames, tSent * sent) {
    float buf[BLOCK];
    int   count = 0;

    for (int done = 0; done < frames; done += BLOCK) {
        int offset = 0;
        int length;

        render(e, buf, BLOCK);

        uint8_t bytes[3];

        while ((length = g2am_midi_out(e, bytes, &offset)) > 0) {
            CHECK((offset >= 0) && (offset < BLOCK), "a message at frame %d of %d", offset, BLOCK);

            if (count < SENT_MAX) {
                memcpy(sent[count].bytes, bytes, 3);
                sent[count].length = length;
                sent[count].at     = done + offset;
                count++;
            }
        }
    }

    return count;
}

static void check_sent(const tSent * sent, int count, int i, int status, int d1, int d2, const char * what) {
    CHECK((i < count) && (sent[i].bytes[0] == status) && (sent[i].bytes[1] == d1) && (sent[i].bytes[2] == d2),
          "%s: message %d of %d is %02X %d %d, wanted %02X %d %d", what, i, count,
          (i < count) ? sent[i].bytes[0] : 0, (i < count) ? sent[i].bytes[1] : 0, (i < count) ? sent[i].bytes[2] : 0, status, d1, d2);
}

static void check_count(int count, int want, const char * what) {
    CHECK(count == want, "%s: %d messages, wanted %d", what, count, want);
}

static void midi(g2am_engine * e, int status, int d1, int d2, int offset) {
    uint8_t bytes[3] = {(uint8_t)status, (uint8_t)d1, (uint8_t)d2};

    OK(e, g2am_midi(e, bytes, ((status & 0xE0) == 0xC0) ? 2 : 3, offset));
}

// Slot A on channel 3, the others on 5, 6 and 7
static g2am_engine * make_midi_engine(void) {
    g2am_engine * e = make_engine(0);

    OK(e, g2am_performance_setting(e, "channel_a", 2));
    OK(e, g2am_performance_setting(e, "channel_b", 4));
    OK(e, g2am_performance_setting(e, "channel_c", 5));
    OK(e, g2am_performance_setting(e, "channel_d", 6));
    OK(e, g2am_clear(e, 0));
    return e;
}

static void test_note_send(void) {
    printf("NoteSend, CtrlSend and PCSend by MIDI\n");
    static tSent  sent[SENT_MAX];
    g2am_engine * e = make_midi_engine();

    // Keyboard Gate -> NoteSend Gate, CtrlSend Send -> PCSend Send: a bank select, then its program
    OK(e, g2am_module_add(e, 0, "voice", 1, "Keyboard"));
    OK(e, g2am_module_add(e, 0, "voice", 2, "NoteSend"));
    OK(e, g2am_module_add(e, 0, "voice", 3, "CtrlSend"));
    OK(e, g2am_module_add(e, 0, "voice", 4, "PCSend"));
    OK(e, g2am_cable_add(e, 0, "voice", 1, 1, 1, 2, 0));
    OK(e, g2am_cable_add(e, 0, "voice", 1, 1, 1, 3, 0));
    OK(e, g2am_cable_add(e, 0, "voice", 3, 0, 1, 4, 0));
    OK(e, g2am_param_set(e, 0, "voice", 2, 0, 0, 90));     // Vel
    OK(e, g2am_param_set(e, 0, "voice", 2, 1, 0, 60));     // Note
    OK(e, g2am_param_set(e, 0, "voice", 2, 2, 0, 9));      // channel 10
    OK(e, g2am_param_set(e, 0, "voice", 3, 0, 0, 0));      // CC 0
    OK(e, g2am_param_set(e, 0, "voice", 3, 1, 0, 0));      // value 0: only Send can send it
    OK(e, g2am_param_set(e, 0, "voice", 3, 2, 0, 16));     // This: channel 3
    OK(e, g2am_param_set(e, 0, "voice", 4, 0, 0, 0));
    OK(e, g2am_param_set(e, 0, "voice", 4, 1, 0, 16));
    OK(e, g2am_commit(e));
    check_count(render_sent(e, SECONDS(0.1), sent), 0, "at rest");

    g2am_note(e, 72, 100, 10);

    int count = render_sent(e, SECONDS(0.1), sent);

    check_count(count, 3, "a key down");
    check_sent(sent, count, 0, 0x99, 60, 90, "NoteSend on 10");
    check_sent(sent, count, 1, 0xB2, 0, 0, "CtrlSend on This");
    check_sent(sent, count, 2, 0xC2, 0, 0, "PCSend after it");
    CHECK((count == 3) && (sent[2].length == 2), "a program change is two bytes");
    CHECK((count == 3) && (sent[0].at >= 10) && (sent[0].at < 80), "the note went at frame %d, the key at 10", sent[0].at);

    // The channel moved with the key down: the note is let go where it went
    OK(e, g2am_param_set(e, 0, "voice", 2, 2, 0, 11));
    OK(e, g2am_commit(e));
    g2am_note(e, 72, 0, 0);
    count = render_sent(e, SECONDS(0.2), sent);
    check_count(count, 1, "the key up");
    check_sent(sent, count, 0, 0x89, 60, 0, "the note off on 10");

    // ... and a patch cleared with the key down leaves no note behind
    g2am_note(e, 72, 100, 0);
    count = render_sent(e, SECONDS(0.1), sent);
    check_sent(sent, count, 0, 0x9B, 60, 90, "NoteSend on 12");
    OK(e, g2am_clear(e, 0));
    build_voice(e, 0);
    OK(e, g2am_commit(e));
    count = render_sent(e, SECONDS(0.1), sent);
    check_count(count, 1, "the patch cleared");
    check_sent(sent, count, 0, 0x8B, 60, 0, "its note off");
    g2am_destroy(e);
}

static void test_dial_send(void) {
    printf("CtrlSend, PCSend and Automate from their dials\n");
    static tSent  sent[SENT_MAX];
    g2am_engine * e     = make_midi_engine();
    int           count = 0;

    OK(e, g2am_module_add(e, 0, "voice", 1, "CtrlSend"));
    OK(e, g2am_module_add(e, 0, "voice", 2, "PCSend"));
    OK(e, g2am_module_add(e, 0, "fx", 1, "Automate"));
    OK(e, g2am_param_set(e, 0, "voice", 1, 0, 0, 74));
    OK(e, g2am_param_set(e, 0, "voice", 1, 1, 0, 50));
    OK(e, g2am_param_set(e, 0, "voice", 1, 1, 1, 51));     // variation 2 has its own
    OK(e, g2am_param_set(e, 0, "voice", 1, 2, 0, 0));
    OK(e, g2am_param_set(e, 0, "voice", 2, 1, 0, 1));
    OK(e, g2am_param_set(e, 0, "fx", 1, 0, 0, 7));
    OK(e, g2am_param_set(e, 0, "fx", 1, 2, 0, 3));         // channel 4
    OK(e, g2am_commit(e));
    check_count(render_sent(e, SECONDS(0.1), sent), 0, "a patch loaded");

    OK(e, g2am_param_set(e, 0, "voice", 1, 1, 0, 52));
    OK(e, g2am_param_set(e, 0, "voice", 2, 0, 0, 12));
    OK(e, g2am_param_set(e, 0, "fx", 1, 1, 0, 33));
    OK(e, g2am_commit(e));
    count = render_sent(e, SECONDS(0.1), sent);
    check_count(count, 3, "three dials moved");
    check_sent(sent, count, 0, 0xB3, 7, 33, "Automate");
    check_sent(sent, count, 1, 0xB0, 74, 52, "CtrlSend");
    check_sent(sent, count, 2, 0xC1, 12, 0, "PCSend");

    OK(e, g2am_patch_setting(e, 0, "variation", 1));
    OK(e, g2am_commit(e));
    check_count(render_sent(e, SECONDS(0.1), sent), 0, "another variation");
    OK(e, g2am_patch_setting(e, 0, "variation", 0));
    OK(e, g2am_commit(e));
    check_count(render_sent(e, SECONDS(0.1), sent), 0, "and back");

    // Automate's dial follows its controller, silently unless Echo is on
    midi(e, 0xB3, 7, 99, 0);
    check_count(render_sent(e, SECONDS(0.1), sent), 0, "CC 7 in, Echo off");
    OK(e, g2am_param_set(e, 0, "fx", 1, 1, 0, 99));        // where it should be by now, so nothing is sent
    OK(e, g2am_commit(e));
    check_count(render_sent(e, SECONDS(0.1), sent), 0, "Automate's dial set to the CC's 99");
    midi(e, 0xB4, 7, 98, 0);
    midi(e, 0xB3, 8, 97, 0);
    check_count(render_sent(e, SECONDS(0.1), sent), 0, "another channel, another controller");
    OK(e, g2am_param_set(e, 0, "fx", 1, 1, 0, 99));        // where it should be by now, so nothing is sent
    OK(e, g2am_commit(e));
    check_count(render_sent(e, SECONDS(0.1), sent), 0, "Automate's dial set to the CC's 99");
    OK(e, g2am_param_set(e, 0, "fx", 1, 3, 0, 1));
    OK(e, g2am_commit(e));
    midi(e, 0xB3, 7, 20, 0);
    count = render_sent(e, SECONDS(0.1), sent);
    check_count(count, 1, "CC 7 in, Echo on");
    check_sent(sent, count, 0, 0xB3, 7, 20, "the echo");

    // A key into In sends the dial as it stands
    OK(e, g2am_module_add(e, 0, "voice", 3, "Keyboard"));
    OK(e, g2am_module_add(e, 0, "voice", 4, "Automate"));
    OK(e, g2am_param_set(e, 0, "voice", 4, 0, 0, 10));
    OK(e, g2am_param_set(e, 0, "voice", 4, 1, 0, 45));
    OK(e, g2am_param_set(e, 0, "voice", 4, 2, 0, 16));
    OK(e, g2am_cable_add(e, 0, "voice", 3, 1, 1, 4, 0));
    OK(e, g2am_commit(e));
    check_count(render_sent(e, SECONDS(0.1), sent), 0, "an Automate added");
    g2am_note(e, 60, 100, 0);
    count = render_sent(e, SECONDS(0.1), sent);
    check_count(count, 1, "Automate's In");
    check_sent(sent, count, 0, 0xB2, 10, 45, "Automate on This");

    // A slot takes no program change
    OK(e, g2am_param_set(e, 0, "voice", 2, 1, 0, 18));
    OK(e, g2am_commit(e));
    OK(e, g2am_param_set(e, 0, "voice", 2, 0, 0, 13));
    OK(e, g2am_commit(e));
    check_count(render_sent(e, SECONDS(0.1), sent), 0, "PCSend to Slot B");
    g2am_destroy(e);
}

static void set_zone(g2am_engine * e, int slot, int module, int from, int low, int high, int transpose, int to, int controllers) {
    int value[6] = {from, low, high, 64 + transpose, to, controllers};

    OK(e, g2am_module_add(e, slot, "voice", module, "NoteZone"));

    for (int p = 0; p < 6; p++) {
        OK(e, g2am_param_set(e, slot, "voice", module, p, 0, value[p]));
    }
}

static void test_note_zone(void) {
    printf("NoteZone\n");
    static tSent  sent[SENT_MAX];
    g2am_engine * e     = make_midi_engine();
    int           count = 0;

    set_zone(e, 0, 1, 16, 0, 59, 12, 10, 0);     // This, below C4: up an octave to channel 11
    set_zone(e, 0, 2, 16, 60, 127, 0, 11, 1);    // This, C4 up: channel 12, controllers too
    set_zone(e, 0, 3, 8, 0, 127, -64, 12, 0);    // channel 9, down 64: channel 13
    set_zone(e, 0, 4, 17, 0, 127, 0, 14, 0);     // the keyboard: channel 15
    OK(e, g2am_commit(e));
    check_count(render_sent(e, SECONDS(0.05), sent), 0, "zones alone");

    midi(e, 0x92, 48, 70, 5);
    midi(e, 0x92, 60, 71, 6);
    midi(e, 0x98, 50, 72, 7);
    count = render_sent(e, SECONDS(0.05), sent);
    check_count(count, 5, "three notes on");
    check_sent(sent, count, 0, 0x9A, 60, 70, "the low zone");
    check_sent(sent, count, 1, 0x9E, 48, 70, "Keyb");      // the selected slot's channel plays as the keyboard
    check_sent(sent, count, 2, 0x9B, 60, 71, "the high zone");
    check_sent(sent, count, 3, 0x9E, 60, 71, "Keyb");
    check_sent(sent, count, 4, 0x9C, 0, 72, "channel 9, not below 0");
    CHECK((count == 5) && (sent[0].at == 5) && (sent[4].at == 7), "at frames %d and %d, wanted 5 and 7", sent[0].at, sent[4].at);

    // Moved with its key down, a zone still lets go what it played
    OK(e, g2am_param_set(e, 0, "voice", 1, 3, 0, 64));
    OK(e, g2am_param_set(e, 0, "voice", 1, 4, 0, 1));
    OK(e, g2am_commit(e));
    midi(e, 0x82, 48, 33, 0);
    midi(e, 0x82, 60, 0, 1);
    midi(e, 0x88, 50, 0, 2);
    count = render_sent(e, SECONDS(0.05), sent);
    check_count(count, 5, "three notes off");
    check_sent(sent, count, 0, 0x8A, 60, sent[0].bytes[2], "the low zone's note off");
    check_sent(sent, count, 4, 0x8C, 0, 0, "channel 9's note off");

    midi(e, 0xB2, 74, 55, 0);
    midi(e, 0xB8, 74, 56, 0);
    count = render_sent(e, SECONDS(0.05), sent);
    check_count(count, 1, "a controller");
    check_sent(sent, count, 0, 0xBB, 74, 55, "Notes+Ctrls alone passes it");

    g2am_note(e, 65, 80, 0);
    count = render_sent(e, SECONDS(0.05), sent);
    check_count(count, 1, "a key");
    check_sent(sent, count, 0, 0x9E, 65, 80, "Keyb");
    g2am_all_notes_off(e);
    count = render_sent(e, SECONDS(0.05), sent);
    check_count(count, 1, "all notes off");
    check_sent(sent, count, 0, 0x8E, 65, 0, "let go");
    g2am_destroy(e);

    // Into another slot: channel 9 plays slot B an octave up, and B's own zone hears it on This
    float * buf = calloc((size_t)SECONDS(0.5), sizeof(float));

    e = make_midi_engine();
    OK(e, g2am_performance_setting(e, "mode", 1));
    OK(e, g2am_performance_setting(e, "enabled_a", 1));
    OK(e, g2am_performance_setting(e, "enabled_b", 1));
    set_zone(e, 0, 1, 8, 0, 127, 12, 18, 0);
    build_voice(e, 1);
    set_zone(e, 1, 5, 16, 0, 127, 0, 15, 0);
    set_zone(e, 1, 6, 16, 0, 127, 0, 18, 0);     // back into slot B: it must end
    OK(e, g2am_commit(e));
    render(e, buf, SECONDS(0.1));
    midi(e, 0x98, 57, 100, 0);
    render(e, buf, BLOCK);

    uint8_t bytes[3] = {0};

    CHECK((g2am_midi_out(e, bytes, NULL) == 3) && (bytes[0] == 0x9F) && (bytes[1] == 69), "slot B's zone sent %02X %d", bytes[0], bytes[1]);
    render(e, buf, SECONDS(0.5));

    double hz = pitch_hz(buf + SECONDS(0.2), SECONDS(0.25));

    CHECK(fabs(cents(hz, 440.0)) < 5.0, "slot B played %.2f Hz, wanted 440", hz);
    midi(e, 0x88, 57, 0, 0);

    for (int i = 0; i < 8; i++) {
        render(e, buf, SECONDS(0.5));
    }
    CHECK(rms(buf, SECONDS(0.5)) < 1e-3, "slot B still sounds at %g", rms(buf, SECONDS(0.5)));
    g2am_destroy(e);
    free(buf);
}

int main(void) {
    printf("%s\n", g2am_version());
    test_lifetime();
    test_silence();
    test_refusals();
    test_note();
    test_midi_and_offset();
    test_morph_range();
    test_variations();
    test_performance();
    test_note_send();
    test_dial_send();
    test_note_zone();
    test_fx_input();
    test_offline();
    test_latency();
    test_lfo_link("Flanger");
    test_lfo_link("Phaser");
    test_idle("StChorus");
    test_idle("Phaser");
    test_idle("Flanger");
    test_output_stage_and_fixed();
    test_module_list();
    printf("%d checks, %d failed\n", sChecks, sFailures);
    return (sFailures == 0) ? 0 : 1;
}
