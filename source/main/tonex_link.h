/*
 The controller of the Stage look for a ToneX One with the IK Multimedia firmware.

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

#ifndef _TONEX_LINK_H
#define _TONEX_LINK_H

#include <stdint.h>

#include "openrig_usb.h"

#ifdef __cplusplus
extern "C" {
#endif

// The same pages and buttons as for OpenRig, fed by the IK protocol code of TonexOneController.
// Values are 0 to 127 like OpenRig's; the settings of the pedal are below in the numbers of the
// OpenRig parameter table where both have them, and in free numbers for the rest.
#define TONEX_LINK_PARAM_GAIN           14
#define TONEX_LINK_PARAM_BASS           15
#define TONEX_LINK_PARAM_MID            16
#define TONEX_LINK_PARAM_TREBLE         17
#define TONEX_LINK_PARAM_VOLUME         18
#define TONEX_LINK_PARAM_BYPASS         19
#define TONEX_LINK_PARAM_PRESENCE       20
#define TONEX_LINK_PARAM_DEPTH          21
#define TONEX_LINK_PARAM_MASTER         22
#define TONEX_LINK_PARAM_CAB_SIM        23      // 127: the cabinet of the preset is heard
#define TONEX_LINK_PARAM_TEMPO_GLOBAL   24      // 127: one tempo for every preset
#define TONEX_LINK_PARAM_INPUT_TRIM     25      // 0..64..127 is -15..0..+15 dB, as with OpenRig
#define TONEX_LINK_PARAM_DIRECT_MONITOR 26
#define TONEX_LINK_PARAM_BPM            27      // 40 to 240

// Effect blocks, always these, in this order of their numbers
enum TonexLinkBlock
{
    TONEX_LINK_GATE,
    TONEX_LINK_COMP,
    TONEX_LINK_EQ,
    TONEX_LINK_AMP,
    TONEX_LINK_CAB,
    TONEX_LINK_MOD,
    TONEX_LINK_DELAY,
    TONEX_LINK_REVERB,
    TONEX_LINK_BLOCK_COUNT
};

// A ToneX One or One+ with the IK firmware is connected
uint8_t tonex_link_active(void);

void tonex_link_get_status(OpenRigStatus* status);
void tonex_link_step_preset(int delta, uint8_t wrap);
void tonex_link_select_preset(uint8_t slot);
// Every parameter of the pedal, for the editor of the app: id TONEX_LINK_RAW_FIRST + its number in the table of
// tonex_params.h. A range is 0 to 127, a switch 0 or 1, a list (a model, a time signature) its number.
#define TONEX_LINK_RAW_FIRST            100
#define TONEX_LINK_RAW_TYPE_SWITCH      0
#define TONEX_LINK_RAW_TYPE_SELECT      1
#define TONEX_LINK_RAW_TYPE_RANGE       2

typedef struct
{
    uint8_t value;
    uint8_t type;
    float min;      // in the units of the pedal
    float max;
} TonexLinkRaw;

// Fills count entries (the number of parameters at most); 0 when the pedal has not sent them
uint16_t tonex_link_read_raw(TonexLinkRaw* raw, uint16_t count);
uint16_t tonex_link_raw_count(void);

// Also takes the ids from TONEX_LINK_RAW_FIRST on
void tonex_link_set_parameter(uint8_t parameter, uint8_t value);
void tonex_link_set_block_enabled(uint8_t block, uint8_t enabled);
void tonex_link_toggle_block_enabled(uint8_t block);
void tonex_link_set_block_parameter(uint8_t block, uint8_t index, uint8_t value);
// Called for every preset change, from the footswitches too
void tonex_link_note_preset(uint32_t slot);
void tonex_link_set_block_model(uint8_t block, uint8_t model);

// For the tests: the conversion between the pedal's values and 0 to 127
uint8_t tonex_link_to_127(float value, float min, float max);
float tonex_link_from_127(uint8_t value, float min, float max);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif
