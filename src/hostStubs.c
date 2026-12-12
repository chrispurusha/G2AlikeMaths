/*
 * G2AlikeMaths - the G2Alike sound engine as a library.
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

// hostStubs.c - what engine/ calls in G2Alike's editor but the library never reaches. Library-only: G2Alike
// compiles engine/ with the real ones from SynthLib.

#include "synthlibQueue.h"

// engine/cableChain.c's cable_send_message() queues a cable edit for the USB thread; the library has no G2 to
// tell. GNU ld refuses the unresolved reference that Apple's linker lets through.
void msg_send(tMessageQueue * msgQueue, const void * content) {
    (void)msgQueue;
    (void)content;
}
