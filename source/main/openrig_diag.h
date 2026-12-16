/*
 Counts signs of a weak power supply, for the phone panel.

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

#ifndef _OPENRIG_DIAG_H
#define _OPENRIG_DIAG_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum OpenRigStart
{
    OPENRIG_START_NORMAL,
    OPENRIG_START_LOW_VOLTAGE,
    OPENRIG_START_CRASH
};

typedef struct
{
    uint8_t start;              // enum OpenRigStart
    uint8_t watched;            // the chip can tell that it was reset
    uint16_t restored;          // times the display was switched on again, kept in flash
    uint16_t low_voltage;       // restarts because of low voltage, kept in flash
    uint32_t errors;            // failed transfers to the chip since the start
} OpenRigDiag;

void openrig_diag_init(void);

// What a look at the chip that switches the backlight found
void openrig_diag_display(uint8_t ok, uint8_t lost);

void openrig_diag_get(OpenRigDiag* diag);
void openrig_diag_clear(void);

// Writes the counters to flash when they changed, at most once a minute. From a task with a large stack.
void openrig_diag_save(uint32_t now_ms);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif
