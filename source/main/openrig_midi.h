/*
 MIDI control changes for a ToneX One running OpenRig.

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
*/

#ifndef _OPENRIG_MIDI_H
#define _OPENRIG_MIDI_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Both use the CC numbers of MidiCommands.md, so existing pedal and footswitch setups carry over.
// Return 0 when the CC has no OpenRig counterpart, or the preset has no such block.
uint8_t openrig_midi_cc(uint8_t cc, uint8_t value);
uint8_t openrig_midi_cc_toggle(uint8_t cc, uint8_t value_1, uint8_t value_2);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif
