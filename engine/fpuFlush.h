/*
 * The sound engine: numbers too small to hear, taken as zero while it renders.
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

#ifndef __FPU_FLUSH_H__
#define __FPU_FLUSH_H__

#include <stdint.h>
#if defined (__x86_64__) || defined (__i386__)
#include <xmmintrin.h>
#endif

// sound-engine-notes §254: the calling thread's mode as it was, to give back after
static inline uintptr_t fpu_flush_denormals(void) {
    uintptr_t old = 0;

#if defined (__x86_64__) || defined (__i386__)
    old = (uintptr_t)_mm_getcsr();
    _mm_setcsr((unsigned int)old | 0x8040u);   // FTZ | DAZ
#elif defined (__aarch64__)
    __asm__ volatile ("mrs %0, fpcr" : "=r" (old));
    __asm__ volatile ("msr fpcr, %0" : : "r" (old | (1u << 24)));
#endif
    return old;
}

static inline void fpu_restore(uintptr_t old) {
#if defined (__x86_64__) || defined (__i386__)
    _mm_setcsr((unsigned int)old);
#elif defined (__aarch64__)
    __asm__ volatile ("msr fpcr, %0" : : "r" (old));
#else
    (void)old;
#endif
}

#endif // __FPU_FLUSH_H__
