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
// The Sampler's grains. Notes: G2Alike/Docs/sound-engine-notes.md §213h, §213i.

#include "samplerGrain.h"

#include <math.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

#define VOICES          (32)
#define COARSE          (8)      // frames to a point of the first, rough search
#define COARSE_MOST     (128)    // points compared
#define REACH_MOST      (96)     // points either side
#define FINE_MOST       (256)    // points of the second, every other frame
#define CLOUD_GRAINS    (24)     // at once, the most

// ---- reading ------------------------------------------------------------------------------------------------------

static int64_t frame_at(const tGrainRead * read, int64_t i) {   // -1 outside the zone
    const tNordZone * z    = read->zone;
    int64_t           loop = z->looped ? (int64_t)z->loopEnd - (int64_t)z->loopStart : 0;

    if ((loop > 0) && ((i >= (int64_t)z->loopEnd) || (read->inLoop && (i < (int64_t)z->loopStart)))) {
        int64_t into = (i - (int64_t)z->loopStart) % loop;

        i = (int64_t)z->loopStart + ((into < 0) ? into + loop : into);
    }
    return ((i < 0) || (i >= (int64_t)z->length)) ? -1 : i;
}

static float mono_at(const tGrainRead * read, int64_t i) {
    const tNordZone * z = read->zone;
    int64_t           k = frame_at(read, i);

    return (k < 0) ? 0.0f : (z->channels == 2) ? 0.5f * (z->data[2 * k] + z->data[(2 * k) + 1]) : z->data[k];
}

void sampler_grain_read(const tGrainRead * read, double at, double * left, double * right) {
    const tNordZone * z    = read->zone;
    double            whole = floor(at), f = at - whole;
    // Catmull-Rom, through the four samples round it
    const double      w[4] = {
        f * (-0.5 + (f * (1.0 - (0.5 * f)))), 1.0 + (f * f * (-2.5 + (1.5 * f))),
        f * (0.5 + (f * (2.0 - (1.5 * f)))),  f * f * (-0.5 + (0.5 * f))
    };

    *left  = 0.0;
    *right = 0.0;

    for (int i = 0; i < 4; i++) {
        int64_t k = frame_at(read, (int64_t)whole + i - 1);

        if (k >= 0) {
            *left  += w[i] * z->data[k * z->channels];
            *right += w[i] * z->data[(k * z->channels) + z->channels - 1];
        }
    }
}

// ---- two grains that join -----------------------------------------------------------------------------------------

static double likeness(const float * a, const float * b, int n) {
    float ab = 0.0f, aa = 0.0f, bb = 0.0f;

    for (int i = 0; i < n; i++) {
        ab += a[i] * b[i];
        aa += a[i] * a[i];
        bb += b[i] * b[i];
    }

    return ab / sqrt(((double)aa * bb) + 1e-12);
}

double sampler_grain_match(const tGrainRead * read, double other, double want, double reach, double overlap, double * alike) {
    static _Thread_local float was[FINE_MOST], near[FINE_MOST + (2 * REACH_MOST) + 1];
    int64_t                    step   = (read->direction < 0.0) ? -1 : 1;
    int64_t                    from = llround(other), to = llround(want);
    int                        points = (int)fmax(4.0, fmin(COARSE_MOST, overlap / COARSE));
    int                        side   = (int)fmin(REACH_MOST, reach / COARSE);
    int                        best   = 0;
    double                     most   = -2.0;

    for (int i = 0; i < points + (2 * side) + 1; i++) {   // each point the mean of its frames
        float a = 0.0f, b = 0.0f;

        for (int k = 0; k < COARSE; k += 2) {
            a += (i < points) ? mono_at(read, from + (step * ((i * COARSE) + k))) : 0.0f;
            b += mono_at(read, to + (step * (((i - side) * COARSE) + k)));
        }

        if (i < points) {
            was[i] = a;
        }
        near[i] = b;
    }

    for (int i = 0; i <= 2 * side; i++) {
        double like = likeness(was, near + i, points) - (0.02 * fabs((double)(i - side)) / (side + 1.0));   // the nearer of equals

        if (like > most) {
            most = like;
            best = i - side;
        }
    }

    // to the frame
    int     fine   = (int)fmax(16.0, fmin(FINE_MOST, overlap / 2.0));
    int64_t centre = to + (step * best * COARSE);
    double  like[(2 * COARSE) + 1];

    for (int i = 0; i < fine; i++) {
        was[i] = mono_at(read, from + (step * i * 2));
    }

    best = 0;
    most = -2.0;

    for (int d = 0; d <= 2 * COARSE; d++) {
        for (int i = 0; i < fine; i++) {
            near[i] = mono_at(read, centre + (step * (((int64_t)i * 2) + d - COARSE)));
        }

        like[d] = likeness(was, near, fine);

        if (like[d] > most) {
            most = like[d];
            best = d;
        }
    }

    double part = 0.0;   // and between frames

    if ((best > 0) && (best < 2 * COARSE)) {
        double bend = like[best - 1] - (2.0 * like[best]) + like[best + 1];

        part = (bend < -1e-9) ? 0.5 * (like[best - 1] - like[best + 1]) / bend : 0.0;
    }
    *alike = fmin(fmax(most, 0.0), 1.0);
    // the other's fraction of a frame is kept, so that the two stay in step
    return (double)centre + ((double)step * (best - COARSE + part)) + (other - (double)from);
}

// ---- many, scattered ----------------------------------------------------------------------------------------------

typedef struct {
    double at;
    double phase, step;     // 0..1 through its window; a step of 0: no grain
    double left, right;
} tCloudGrain;

typedef struct {
    tCloudGrain grain[CLOUD_GRAINS];
    double      due;        // samples until the next
    double      level;
    uint32_t    seed;
} tCloudVoice;

struct tSamplerCloud {
    tCloudVoice voice[VOICES];
};

void sampler_cloud_prepare(_Atomic(tSamplerCloud *) * cloud) {
    if (atomic_load(cloud) == NULL) {
        tSamplerCloud * none = NULL, * made = calloc(1, sizeof(tSamplerCloud));

        if (!atomic_compare_exchange_strong(cloud, &none, made)) {    // another build got there first
            free(made);
        }
    }
}

void sampler_cloud_rest(tSamplerCloud * cloud, uint32_t voice, uint32_t seed) {
    if ((cloud != NULL) && (voice < VOICES)) {
        memset(&cloud->voice[voice], 0, sizeof(cloud->voice[voice]));
        cloud->voice[voice].seed = seed;
    }
}

static double chance(tCloudVoice * v) {   // -1..1
    v->seed = (v->seed * 1664525u) + 1013904223u;
    return ((double)(v->seed >> 8) / 8388608.0) - 1.0;
}

static void begin(tCloudVoice * v, const tCloudSettings * set, double phase) {
    for (int i = 0; i < CLOUD_GRAINS; i++) {
        tCloudGrain * g = &v->grain[i];

        if (g->step <= 0.0) {
            double pan = chance(v) * set->width;

            g->at    = fabs(set->at + (chance(v) * set->scatter));   // off the front, it comes back in
            g->step  = 1.0 / (set->length * (1.0 + (0.25 * chance(v))));
            g->phase = phase;
            g->left  = sqrt(1.0 - pan);
            g->right = sqrt(1.0 + pan);
            return;
        }
    }
}

void sampler_cloud_step(tSamplerCloud * cloud, uint32_t voice, const tGrainRead * read, const tCloudSettings * set, double * left, double * right) {
    *left  = 0.0;
    *right = 0.0;

    if ((cloud == NULL) || (voice >= VOICES)) {
        return;
    }
    tCloudVoice * v     = &cloud->voice[voice];

    if (set->at >= 0.0) {
        if (v->level == 0.0) {   // a note's start: a grain already at its loudest, so that it speaks at once
            begin(v, set, 0.5);
        }
        v->due -= 1.0;

        if (v->due <= 0.0) {
            begin(v, set, 0.0);
            v->due += fmax(1.0, set->length / set->density * (1.0 + (0.5 * chance(v))));
        }
    }
    double        power = 0.0;

    for (int i = 0; i < CLOUD_GRAINS; i++) {
        tCloudGrain * g = &v->grain[i];

        if (g->step > 0.0) {
            double window = 4.0 * g->phase * (1.0 - g->phase), l, r;

            window   *= window;   // near enough a Hann, with no cosine
            sampler_grain_read(read, g->at, &l, &r);
            *left    += l * window * g->left;
            *right   += r * window * g->right;
            power    += window * window;
            g->at    += set->rate * read->direction;
            g->phase += g->step;

            if (g->phase >= 1.0) {
                g->step = 0.0;
            }
        }
    }

    v->level = fmax(power, 0.25);
    *left   /= sqrt(v->level);
    *right  /= sqrt(v->level);
}
