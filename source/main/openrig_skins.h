/*
 Amp and pedal pictures for presets, and the settings of the OpenRig UI.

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

#ifndef _OPENRIG_SKINS_H
#define _OPENRIG_SKINS_H

#include <stdint.h>

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

#define OPENRIG_SKIN_NONE       0xFF

// A picture scaled to fit a box, kept in PSRAM
typedef struct
{
    lv_img_dsc_t image;
    uint8_t* data;
    uint32_t capacity;
    uint8_t index;
    uint8_t valid;
} OpenRigSkin;

void openrig_skins_init(void);

// Pictures in the skins partition, 0 when it is empty
uint8_t openrig_skins_count(void);
// For the diagnostics: how many pictures could not be loaded, and why the last one could not
// (1: no index, 2: not a picture, 3: no memory)
void openrig_skin_failures(uint16_t* count, uint8_t* reason, uint8_t* index);

// Scales picture "index" into the box. Returns 0 when there is no such picture.
uint8_t openrig_skin_load(OpenRigSkin* skin, uint8_t index, uint16_t max_width, uint16_t max_height);
void openrig_skin_free(OpenRigSkin* skin);

uint8_t openrig_settings_skin(uint8_t slot);
void openrig_settings_set_skin(uint8_t slot, uint8_t index);
uint8_t openrig_settings_swap_footswitches(void);
void openrig_settings_set_swap_footswitches(uint8_t swap);

// Buttons and actions of openrig_buttons.h, unchecked: use the functions there
uint8_t openrig_settings_button(uint8_t button);
void openrig_settings_set_button(uint8_t button, uint8_t action);
void openrig_settings_reset_buttons(void);
// How long a button is held before its hold action, in seconds (1 to 3)
uint8_t openrig_settings_hold_seconds(void);
void openrig_settings_set_hold_seconds(uint8_t seconds);

uint8_t openrig_settings_language(void);       // OpenRigLanguage
void openrig_settings_set_language(uint8_t language);

// Inputs of the external board (SX1509, 0 to 15) that the left and right switch are wired to.
// Choosing the input of the other one exchanges them.
uint8_t openrig_settings_input(uint8_t right);
void openrig_settings_set_input(uint8_t right, uint8_t input);

// Writes changed settings to flash. Not from an LVGL event: it needs the stack.
void openrig_settings_save(void);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif
