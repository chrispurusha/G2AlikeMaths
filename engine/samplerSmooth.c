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
// The Sampler's smooth stretching. Notes: G2Alike/Docs/sound-engine-notes.md §213g.

#include "samplerSmooth.h"

#include <math.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

#include "synthlibBetween.h"
#include "synthlibStretch.h"

#define VOICES        (32)
#define FRAME_MOST    (0.186)  // seconds at ROOM_RATE: the most a voice's stretchers have room for
#define ROOM_RATE     (44100.0)
#define JOIN_S        (0.005)  // from one stretch to the next, all of it before the attack
#define JOIN_MOST     (0.66)   // ... of a short one
#define AHEAD_S       (3600.0) // where a loop with no attack in it is aimed: so far off that only the speed tells

_Static_assert((int)eSynthLibMaterialCount <= NORD_ZONE_FRAMES, "NORD_ZONE_FRAMES is too small for the materials");

typedef struct {
    _Atomic bool       ready;
    tSynthLibStretch * stretch[2];   // by turns, one to an attack
    bool               on, joining, toAttack;
    int                turn;
    const tNordZone *  zone;
    uint32_t           material;
    double             was, round;   // the last frame asked for, and what the loop's rounds since the start add to it
    double             end;          // where the one that plays is bound, in frames of the loop written out
    double             length;       // samples it had to get there
    double             in, inStep;   // how far the next has come in
} tSmoothVoice;

struct tSamplerSmooth {
    tSmoothVoice voice[VOICES];
};

// ---- the thread that builds the patch -----------------------------------------------------------------------------

static const float kNothing[2];

static tNordZoneMap * map_zone(const tNordZone * zone) {
    tNordZoneMap * map  = calloc(1, sizeof(*map));
    float *        side = (zone->channels == 2) ? malloc(sizeof(float) * 2 * ((size_t)zone->length + 1)) : NULL;
    const float *  l = zone->data, * r = zone->data;

    if ((map == NULL) || ((zone->channels == 2) && (side == NULL))) {
        free(map);
        free(side);
        return NULL;
    }

    if (side != NULL) {
        for (uint32_t i = 0; i < zone->length; i++) {
            side[i]                = zone->data[2 * i];
            side[zone->length + i] = zone->data[(2 * i) + 1];
        }

        l = side;
        r = side + zone->length;
    }
    synthlib_stretch_frames(l, r, zone->length, zone->sampleRate, map->frame);
    map->attack = synthlib_stretch_attacks(l, r, zone->length, zone->sampleRate, &map->count);
    map->count  = (map->attack == NULL) ? 0 : map->count;
    free(side);
    return map;
}

void sampler_smooth_prepare(_Atomic(tSamplerSmooth *) * smooth, uint32_t voices, const tNordSample * sample) {
    tSamplerSmooth * s = atomic_load(smooth);

    synthlib_between_prepare();

    for (uint32_t z = 0; z < sample->zoneCount; z++) {
        tNordZone * zone = (tNordZone *)&sample->zone[z];

        if ((atomic_load(&zone->map) == NULL) && (zone->data != NULL) && (zone->length > 0u)) {
            tNordZoneMap * none = NULL, * map = map_zone(zone);

            if (!atomic_compare_exchange_strong(&zone->map, &none, map) && (map != NULL)) {   // another build got there first
                free(map->attack);
                free(map);
            }
        }
    }

    if (s == NULL) {
        s = calloc(1, sizeof(*s));

        if (s == NULL) {
            return;
        }
        atomic_store(smooth, s);
    }

    for (uint32_t v = 0; (v < voices) && (v < VOICES); v++) {
        tSynthLibSound room = {.left = &kNothing[0], .right = &kNothing[1], .rate = ROOM_RATE, .frame = FRAME_MOST};

        if (!atomic_load(&s->voice[v].ready)) {
            s->voice[v].stretch[0] = synthlib_stretch_create(&room);
            s->voice[v].stretch[1] = synthlib_stretch_create(&room);

            if ((s->voice[v].stretch[0] == NULL) || (s->voice[v].stretch[1] == NULL)) {
                synthlib_stretch_destroy(s->voice[v].stretch[0]);
                synthlib_stretch_destroy(s->voice[v].stretch[1]);
                return;
            }
            atomic_store(&s->voice[v].ready, true);
        }
    }
}

// ---- the audio thread ---------------------------------------------------------------------------------------------

// The first attack more than a frame on from pos, the loop written out; false for none
static bool next_attack(const tNordZone * zone, const tNordZoneMap * map, double pos, double * at) {
    double loop  = zone->looped ? (double)zone->loopEnd - (double)zone->loopStart : 0.0;
    double last  = (loop > 0.0) ? (double)zone->loopEnd : (double)zone->length;

    for (int i = 0; i < map->count; i++) {
        if ((map->attack[i] > pos + 1.0) && (map->attack[i] < last)) {
            *at = map->attack[i];
            return true;
        }
    }

    if (loop <= 0.0) {
        return false;
    }
    double turns = fmax(1.0, floor((pos - (double)zone->loopStart) / loop));

    for (int more = 0; more < 2; more++, turns += 1.0) {
        for (int i = 0; i < map->count; i++) {
            double a = map->attack[i] + (turns * loop);

            if ((map->attack[i] >= (int64_t)zone->loopStart) && (map->attack[i] < last) && (a > pos + 1.0)) {
                *at = a;
                return true;
            }
        }
    }

    return false;
}

static void aim(tSmoothVoice * v, const tNordZoneMap * map, double pos, double speed, double rate) {
    v->toAttack = next_attack(v->zone, map, pos, &v->end);

    if (!v->toAttack) {
        v->end = v->zone->looped ? pos + (AHEAD_S * v->zone->sampleRate) : (double)v->zone->length;
    }
    v->joining  = false;
    v->length   = (v->end - pos) / (speed * rate);
    synthlib_stretch_aim(v->stretch[v->turn], v->end, (v->end - pos) / speed);
}

static void begin(tSmoothVoice * v, const tNordZone * zone, const tNordZoneMap * map, uint32_t material, double at, double speed, double rate) {
    tSynthLibSound sound = {
        .left  = zone->data,           .right  = (zone->channels == 2) ? zone->data + 1 : zone->data, .frames    = zone->length,    .rate    = zone->sampleRate,
        .frame = map->frame[material], .stride = (int)zone->channels,                                 .loopStart = zone->loopStart, .loopEnd = zone->looped ? zone->loopEnd : 0
    };

    synthlib_stretch_sound(v->stretch[0], &sound);
    synthlib_stretch_sound(v->stretch[1], &sound);
    v->zone     = zone;
    v->material = material;
    v->round    = 0.0;
    v->on       = true;
    synthlib_stretch_start(v->stretch[v->turn], at, at);
    aim(v, map, at, speed, rate);
}

bool sampler_smooth_read(tSamplerSmooth * smooth, uint32_t voice, const tNordZone * zone, uint32_t material, double at, double speed, double rate,
                         double sampleRate, double * left, double * right) {
    const tNordZoneMap * map  = atomic_load_explicit(&zone->map, memory_order_acquire);
    tSmoothVoice *       v    = ((smooth != NULL) && (voice < VOICES)) ? &smooth->voice[voice] : NULL;
    double               loop = (double)zone->loopEnd - (double)zone->loopStart;
    float                l, r;

    if ((v == NULL) || (map == NULL) || (material >= eSynthLibMaterialCount) || !atomic_load_explicit(&v->ready, memory_order_acquire)) {
        return false;
    }

    if (v->on && zone->looped && (at < v->was - (0.5 * loop))) {   // it went round
        v->round += loop;
    }
    double               pos  = at + v->round;

    if (!v->on || (v->zone != zone) || (v->material != material) || (pos >= v->end + (JOIN_S * zone->sampleRate))) {
        begin(v, zone, map, material, at, speed, rate);
        pos = at;
    } else if ((pos >= v->end) || (v->joining && (v->in >= 1.0))) {
        if (!v->joining) {   // nothing was on its way in: from here, then
            synthlib_stretch_start(v->stretch[1 - v->turn], pos, pos);
        }
        v->turn = 1 - v->turn;
        aim(v, map, fmax(pos, v->end - 1.0), speed, rate);
    }
    v->was = at;

    double               due  = fmax(0.0, (v->end - pos) / (speed * rate));  // samples

    if (!v->joining && v->toAttack && (due <= fmin(JOIN_S * sampleRate, JOIN_MOST * v->length)) && (v->end - (due * rate) >= 0.0)) {
        v->joining = true;
        v->in      = 0.0;
        v->inStep  = 1.0 / (due + 1.0);
        synthlib_stretch_start(v->stretch[1 - v->turn], v->end - (due * rate), v->end);
    }
    synthlib_stretch_read(v->stretch[v->turn], rate, fmax(0.0, (v->end - pos) / speed), &l, &r);

    if (v->joining) {
        float a, b;

        synthlib_stretch_read(v->stretch[1 - v->turn], rate, INFINITY, &a, &b);
        v->in = fmin(1.0, v->in + v->inStep);
        l    += (float)v->in * (a - l);
        r    += (float)v->in * (b - r);
    }
    *left  = l;
    *right = r;
    return true;
}

void sampler_smooth_rest(tSamplerSmooth * smooth, uint32_t voice) {
    if ((smooth != NULL) && (voice < VOICES)) {
        smooth->voice[voice].on = false;
    }
}
