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
// Notes: G2Alike/Docs/sound-engine-notes.md §213g.

#ifndef __SAMPLER_SMOOTH_H__
#define __SAMPLER_SMOOTH_H__

#include <stdbool.h>
#include <stdint.h>

#include "nordSample.h"

typedef struct tSamplerSmooth tSamplerSmooth;   // one Sampler's, for all its voices

// The thread that builds the patch. The Sampler's stretchers, made for so many voices, and its file looked over; what was
// made before is kept. notes §213g
void sampler_smooth_prepare(_Atomic(tSamplerSmooth *) * smooth, uint32_t voices, const tNordSample * sample);

// The audio thread. The next sample of a voice at frame at of the zone, moving on speed times rate frames a sample and heard at
// rate frames a sample. material is a tSynthLibMaterial. False where it has nothing ready for that voice.
bool sampler_smooth_read(tSamplerSmooth * smooth, uint32_t voice, const tNordZone * zone, uint32_t material, double at, double speed, double rate, double sampleRate, double * left, double * right);
void sampler_smooth_rest(tSamplerSmooth * smooth, uint32_t voice);   // the next read begins afresh

#endif // __SAMPLER_SMOOTH_H__
