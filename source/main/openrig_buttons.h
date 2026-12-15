/*
 What the footswitches and the buttons of a MIDI pedal do.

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

#ifndef _OPENRIG_BUTTONS_H
#define _OPENRIG_BUTTONS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// The things that can be given an action. The program numbers are those of an M-Vave Chocolate (0 to
// 15 on the wire, shown as 1 to 16).
enum OpenRigButton
{
    OPENRIG_BUTTON_LEFT_PRESS,
    OPENRIG_BUTTON_LEFT_HOLD,
    OPENRIG_BUTTON_RIGHT_PRESS,
    OPENRIG_BUTTON_RIGHT_HOLD,
    OPENRIG_BUTTON_PROGRAM,
    OPENRIG_BUTTON_COUNT = OPENRIG_BUTTON_PROGRAM + 16
};

// Stored in flash: only append
enum OpenRigAction
{
    OPENRIG_ACTION_NONE = 0,
    OPENRIG_ACTION_PREVIOUS,
    OPENRIG_ACTION_NEXT,
    OPENRIG_ACTION_TUNER,
    OPENRIG_ACTION_BYPASS,
    OPENRIG_ACTION_FREEZE,
    OPENRIG_ACTION_LOOPER_TAP,
    OPENRIG_ACTION_LOOPER_STOP,
    OPENRIG_ACTION_LOOPER_CLEAR,
    OPENRIG_ACTION_COMMAND_COUNT,
    OPENRIG_ACTION_PRESET = 0x20,       // + slot
    OPENRIG_ACTION_EFFECT = 0x40,       // + block category: on / off
    OPENRIG_ACTION_DEFAULT = 0xFF       // program numbers: the preset of the PC map
};

uint8_t openrig_action_valid(uint8_t action);

// 0 when the button or the action does not exist
uint8_t openrig_button_set(uint8_t button, uint8_t action);
uint8_t openrig_button_action(uint8_t button);

// Runs an action now
void openrig_action_run(uint8_t action);

// Runs the action of a button and remembers which one it was
void openrig_button_run(uint8_t button);

// A program change. Returns 0 when the normal handling should select a preset.
uint8_t openrig_button_program(uint8_t program);

// The external board as the footswitch task sees it, for the page that tells which input is which
#define OPENRIG_INPUT_NONE      0xFF

typedef struct
{
    uint8_t found;              // the board answered at startup
    uint8_t used;               // its layout is the one with a left and a right switch
    uint8_t last;               // input pressed last, or OPENRIG_INPUT_NONE
    uint16_t pressed;           // inputs that are pressed now
} OpenRigInputs;

void openrig_inputs_found(uint8_t found, uint8_t used);
void openrig_inputs_update(uint16_t pressed);
void openrig_inputs_get(OpenRigInputs* inputs);

// The button used last, for the screen that assigns them; "count" changes with every use
uint8_t openrig_button_last(uint8_t* count);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif
