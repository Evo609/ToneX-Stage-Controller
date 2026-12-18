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

#include "openrig_buttons.h"

#include <stdlib.h>

#include "openrig_protocol.h"
#include "openrig_skins.h"
#include "openrig_usb.h"

#define PARAMETER_BYPASS        19
#define PARAMETER_FREEZE        33
#define CATEGORY_MOD_1          6
#define CATEGORY_MOD_2          7
#define CATEGORY_FREEZE         12
#define CATEGORY_AMP            32
#define CATEGORY_CAB            33
#define CATEGORY_LIMIT          64
#define FREEZE_LATCH            0
#define NO_BLOCK                0xFF

static uint8_t last_button;
static uint8_t last_count;
static OpenRigInputs external = { .last = OPENRIG_INPUT_NONE };

static uint8_t is_effect(uint8_t category)
{
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    // the effects of the IK firmware that can be switched; its EQ is always on
    return (category == 1) || (category == 2) || (category == 6) || (category == 9) || (category == 10) ||
           (category == CATEGORY_AMP) || (category == CATEGORY_CAB);
#endif
    return ((category >= 1) && (category <= 15) && (category != CATEGORY_MOD_2) && (category != CATEGORY_FREEZE)) ||
           (category == CATEGORY_AMP) || (category == CATEGORY_CAB);
}

uint8_t openrig_action_valid(uint8_t action)
{
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    // the IK firmware tells nothing about its tuner, and has no freeze and no looper
    if ((action == OPENRIG_ACTION_TUNER) || ((action >= OPENRIG_ACTION_FREEZE) && (action <= OPENRIG_ACTION_LOOPER_CLEAR)))
        return 0;
#endif
    return (action < OPENRIG_ACTION_COMMAND_COUNT) ||
           ((action >= OPENRIG_ACTION_PRESET) && (action < (OPENRIG_ACTION_PRESET + OPENRIG_PRESET_COUNT))) ||
           ((action >= OPENRIG_ACTION_EFFECT) && (action < (OPENRIG_ACTION_EFFECT + CATEGORY_LIMIT)) &&
            is_effect(action - OPENRIG_ACTION_EFFECT));
}

uint8_t openrig_button_set(uint8_t button, uint8_t action)
{
    if ((button >= OPENRIG_BUTTON_COUNT) ||
        (!openrig_action_valid(action) && !((button >= OPENRIG_BUTTON_PROGRAM) && (action == OPENRIG_ACTION_DEFAULT))))
        return 0;
    openrig_settings_set_button(button, action);
    return 1;
}

uint8_t openrig_button_action(uint8_t button)
{
    return (button < OPENRIG_BUTTON_COUNT) ? openrig_settings_button(button) : OPENRIG_ACTION_NONE;
}

static uint8_t in_category(const OpenRigBlock* block, uint8_t category)
{
    return (block->category == category) || ((category == CATEGORY_MOD_1) && (block->category == CATEGORY_MOD_2));
}

// With two blocks of a kind, such as two delays, a button keeps to the one that it switched first in
// this preset. It starts with one that is on.
static uint8_t find_effect(const OpenRigStatus* status, uint8_t category)
{
    static uint8_t chosen[CATEGORY_LIMIT];
    static uint8_t chosen_slot[CATEGORY_LIMIT];
    static uint8_t chosen_valid[CATEGORY_LIMIT];
    uint8_t found = NO_BLOCK;

    if (chosen_valid[category] && (chosen_slot[category] == status->active_slot) &&
        in_category(&status->block[chosen[category]], category))
        return chosen[category];

    for (uint8_t index = 0; index < OPENRIG_BLOCK_COUNT; index++)
    {
        uint8_t id = status->chain_order[index];

        if (!in_category(&status->block[id], category))
            continue;
        if (found == NO_BLOCK)
            found = id;
        if (status->block[id].flags & 1U)
        {
            found = id;
            break;
        }
    }
    if (found != NO_BLOCK)
    {
        chosen[category] = found;
        chosen_slot[category] = status->active_slot;
        chosen_valid[category] = 1;
    }
    return found;
}

static void run_freeze(const OpenRigStatus* status)
{
    uint8_t latch = 0;

    for (uint8_t id = 0; (id < OPENRIG_BLOCK_COUNT) && status->blocks_known; id++)
        latch |= (status->block[id].category == CATEGORY_FREEZE) && (status->block[id].model == FREEZE_LATCH);

    // Latch: each press starts or ends it. Momentary: it lasts as long as the trigger is down.
    if (latch)
        openrig_usb_pulse_parameter(PARAMETER_FREEZE);
    else
        openrig_usb_set_parameter(PARAMETER_FREEZE, (status->parameters[PARAMETER_FREEZE] >= 64) ? 0 : 127);
}

void openrig_action_run(uint8_t action)
{
    OpenRigStatus* status;

    if ((action >= OPENRIG_ACTION_PRESET) && (action < (OPENRIG_ACTION_PRESET + OPENRIG_PRESET_COUNT)))
    {
        openrig_usb_select_preset(action - OPENRIG_ACTION_PRESET);
        return;
    }

    switch (action)
    {
        case OPENRIG_ACTION_PREVIOUS:
            openrig_usb_step_preset(-1);
            return;
        case OPENRIG_ACTION_NEXT:
            openrig_usb_step_preset(1);
            return;
        case OPENRIG_ACTION_TUNER:
            openrig_usb_toggle_tuner();
            return;
        case OPENRIG_ACTION_LOOPER_TAP:
            openrig_usb_looper(OPENRIG_LOOPER_TAP, OPENRIG_LOOPER_SELECTED, 0);
            return;
        case OPENRIG_ACTION_LOOPER_STOP:
            openrig_usb_looper(OPENRIG_LOOPER_STOP_ALL, 0, 0);
            return;
        case OPENRIG_ACTION_LOOPER_CLEAR:
            openrig_usb_looper(OPENRIG_LOOPER_CLEAR, OPENRIG_LOOPER_SELECTED, 0);
            return;
        default:
            break;
    }

    // the rest depends on what is on now; too large for the stacks of the tasks that get here
    status = malloc(sizeof(OpenRigStatus));
    if (status == NULL)
        return;
    if (openrig_usb_get_status(status))
    {
        if ((action == OPENRIG_ACTION_BYPASS) && status->parameters_known)
            openrig_usb_set_parameter(PARAMETER_BYPASS, (status->parameters[PARAMETER_BYPASS] >= 64) ? 0 : 127);
        else if (action == OPENRIG_ACTION_FREEZE)
            run_freeze(status);
        else if ((action >= OPENRIG_ACTION_EFFECT) && openrig_action_valid(action) && status->blocks_known)
        {
            uint8_t block = find_effect(status, action - OPENRIG_ACTION_EFFECT);

            if (block != NO_BLOCK)
                openrig_usb_toggle_block_enabled(block);
        }
    }
    free(status);
}

static void remember(uint8_t button)
{
    last_button = button;
    last_count++;
}

void openrig_button_run(uint8_t button)
{
    remember(button);
    openrig_action_run(openrig_button_action(button));
}

uint8_t openrig_button_program(uint8_t program)
{
    uint8_t button = OPENRIG_BUTTON_PROGRAM + program;
    uint8_t action;

    if (program >= (OPENRIG_BUTTON_COUNT - OPENRIG_BUTTON_PROGRAM))
        return 0;
    remember(button);
    action = openrig_button_action(button);
    if (action == OPENRIG_ACTION_DEFAULT)
        return 0;
    openrig_action_run(action);
    return 1;
}

void openrig_inputs_found(uint8_t found, uint8_t used)
{
    external.found = found;
    external.used = used;
}

void openrig_inputs_update(uint16_t pressed)
{
    uint16_t fresh = pressed & (uint16_t)~external.pressed;

    for (uint8_t input = 0; input < 16; input++)
    {
        // a single switch; more at once is a chord or a bad read
        if (fresh == (1U << input))
            external.last = input;
    }
    external.pressed = pressed;
}

void openrig_inputs_get(OpenRigInputs* inputs)
{
    *inputs = external;
}

uint8_t openrig_button_last(uint8_t* count)
{
    *count = last_count;
    return last_button;
}
