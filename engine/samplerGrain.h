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
// Notes: G2Alike/Docs/sound-engine-notes.md §213h, §213i.

#ifndef __SAMPLER_GRAIN_H__
#define __SAMPLER_GRAIN_H__

#include <stdbool.h>
#include <stdint.h>

#include "nordSample.h"

typedef struct {                 // where a grain reads, and how
    const tNordZone * zone;
    bool              inLoop;    // it goes round the loop backwards too
    double            direction; // 1 or -1
} tGrainRead;

// notes §213h - near want, where the sound is most like what it is from other on: how alike the two are, 0..1, in alike
double sampler_grain_match(const tGrainRead * read, double other, double want, double reach, double overlap, double * alike);
void sampler_grain_read(const tGrainRead * read, double at, double * left, double * right); // silence outside the zone

typedef struct tSamplerCloud tSamplerCloud;                                                 // notes §213i - one Sampler's, for all its voices

typedef struct {
    double at;        // the playhead, below 0 once it is past an end: no more grains begin
    double rate;      // frames of the zone a sample
    double length;    // of a grain, in samples
    double scatter;   // frames either side of the playhead
    double density;   // grains at once
    double width;     // 0..1
} tCloudSettings;

void sampler_cloud_prepare(_Atomic(tSamplerCloud *) * cloud);   // the thread that builds the patch; kept for good
void sampler_cloud_rest(tSamplerCloud * cloud, uint32_t voice, uint32_t seed);
void sampler_cloud_step(tSamplerCloud * cloud, uint32_t voice, const tGrainRead * read, const tCloudSettings * set, double * left, double * right);

#endif // __SAMPLER_GRAIN_H__
