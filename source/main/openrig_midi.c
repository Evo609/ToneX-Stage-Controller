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

#include "openrig_midi.h"

#include <stdlib.h>
#include <string.h>

#include "openrig_buttons.h"
#include "openrig_catalog.h"
#include "openrig_usb.h"

#define CC_SWITCH_ON            64
#define FREEZE_PARAMETER_ID     33
#define BLOCK_FLAG_ON           0x01

enum CCKind
{
    CC_PARAMETER,       // a pedal parameter: target = parameter id
    CC_SWITCH,          // a pedal parameter that is on or off
    CC_BLOCK_POWER,     // on / off of the first block of a category
    CC_BLOCK_VALUE,     // a named knob of the first block of a category
    CC_CAB_BYPASS,
    CC_PRESET_DOWN,
    CC_PRESET_UP,
    CC_PRESET_SELECT,
    CC_LOOPER
};

typedef struct
{
    uint8_t cc;
    uint8_t kind;
    uint8_t target;             // parameter id, block category or looper op
    uint8_t other_category;     // second category to look in, 0 = none
    const char* knob;
} CCEntry;

static const CCEntry cc_table[] =
{
    // Builty's numbers
    { 2,   CC_BLOCK_POWER, 9, 0, NULL },            // delay
    { 5,   CC_BLOCK_VALUE, 9, 0, "Time" },
    { 6,   CC_BLOCK_VALUE, 9, 0, "Feedback" },
    { 8,   CC_BLOCK_VALUE, 9, 0, "Mix" },
    { 92,  CC_BLOCK_VALUE, 9, 0, "Time" },
    { 93,  CC_BLOCK_VALUE, 9, 0, "Feedback" },
    { 95,  CC_BLOCK_VALUE, 9, 0, "Mix" },
    { 9,   CC_SWITCH, 30, 0, NULL },                // tuner
    { 14,  CC_BLOCK_POWER, 1, 0, NULL },            // gate
    { 15,  CC_BLOCK_VALUE, 1, 0, "Threshold" },
    { 16,  CC_BLOCK_VALUE, 1, 0, "Release" },
    { 18,  CC_BLOCK_POWER, 2, 0, NULL },            // compressor
    { 19,  CC_BLOCK_VALUE, 2, 0, "Threshold" },
    { 20,  CC_BLOCK_VALUE, 2, 0, "Level" },
    { 21,  CC_BLOCK_VALUE, 2, 0, "Attack" },
    { 23,  CC_PARAMETER, 15, 0, NULL },             // bass, mid, treble
    { 25,  CC_PARAMETER, 16, 0, NULL },
    { 28,  CC_PARAMETER, 17, 0, NULL },
    { 32,  CC_BLOCK_POWER, 6, 7, NULL },            // modulation
    { 35,  CC_BLOCK_VALUE, 6, 7, "Rate" },
    { 36,  CC_BLOCK_VALUE, 6, 7, "Depth" },
    { 37,  CC_BLOCK_VALUE, 6, 7, "Mix" },
    { 39,  CC_BLOCK_VALUE, 7, 6, "Rate" },
    { 42,  CC_BLOCK_VALUE, 7, 6, "Mix" },
    { 44,  CC_BLOCK_VALUE, 7, 6, "Rate" },
    { 45,  CC_BLOCK_VALUE, 7, 6, "Depth" },
    { 46,  CC_BLOCK_VALUE, 7, 6, "Mix" },
    { 48,  CC_BLOCK_VALUE, 6, 7, "Rate" },
    { 49,  CC_BLOCK_VALUE, 6, 7, "Depth" },
    { 50,  CC_BLOCK_VALUE, 6, 7, "Feedback" },
    { 51,  CC_BLOCK_VALUE, 6, 7, "Mix" },
    { 75,  CC_BLOCK_POWER, 10, 0, NULL },           // reverb
    { 59,  CC_BLOCK_VALUE, 10, 0, "Decay" },
    { 62,  CC_BLOCK_VALUE, 10, 0, "Mix" },
    { 63,  CC_BLOCK_VALUE, 10, 0, "Decay" },
    { 66,  CC_BLOCK_VALUE, 10, 0, "Mix" },
    { 67,  CC_BLOCK_VALUE, 10, 0, "Decay" },
    { 70,  CC_BLOCK_VALUE, 10, 0, "Mix" },
    { 71,  CC_BLOCK_VALUE, 10, 0, "Decay" },
    { 74,  CC_BLOCK_VALUE, 10, 0, "Mix" },
    { 76,  CC_BLOCK_VALUE, 10, 0, "Decay" },
    { 79,  CC_BLOCK_VALUE, 10, 0, "Mix" },
    { 80,  CC_BLOCK_VALUE, 10, 0, "Decay" },
    { 83,  CC_BLOCK_VALUE, 10, 0, "Mix" },
    { 86,  CC_PRESET_DOWN, 0, 0, NULL },
    { 87,  CC_PRESET_UP, 0, 0, NULL },
    { 102, CC_PARAMETER, 14, 0, NULL },             // gain
    { 103, CC_PARAMETER, 18, 0, NULL },             // volume
    { 116, CC_PARAMETER, 25, 0, NULL },             // input trim
    { 117, CC_CAB_BYPASS, 33, 0, NULL },
    { 122, CC_PARAMETER, 18, 0, NULL },
    { 127, CC_PRESET_SELECT, 0, 0, NULL },

    // OpenRig extras, on numbers that Builty leaves unused
    { 12,  CC_SWITCH, 19, 0, NULL },                // bypass
    { 57,  CC_BLOCK_POWER, 3, 0, NULL },            // drive
    { 58,  CC_BLOCK_POWER, 13, 0, NULL },           // boost / fuzz
    { 89,  CC_LOOPER, OPENRIG_LOOPER_TAP, 0, NULL },
    { 90,  CC_LOOPER, OPENRIG_LOOPER_STOP_ALL, 0, NULL },
    { 96,  CC_BLOCK_POWER, 4, 0, NULL },            // EQ
    { 97,  CC_BLOCK_POWER, 5, 0, NULL },            // filter / wah
    { 98,  CC_BLOCK_POWER, 8, 0, NULL },            // pitch
    { 11,  CC_BLOCK_VALUE, 5, 0, "Pedal" },         // expression pedal: manual wah
    { 101, CC_SWITCH, 33, 0, NULL },                // freeze
    { 105, CC_BLOCK_POWER, 14, 0, NULL },           // feedbacker
};

static const CCEntry* find_entry(uint8_t cc)
{
    for (size_t index = 0; index < (sizeof(cc_table) / sizeof(cc_table[0])); index++)
    {
        if (cc_table[index].cc == cc)
            return &cc_table[index];
    }
    return NULL;
}

// First block of the category in the signal chain; one that is on is preferred
static int find_block(const OpenRigStatus* status, uint8_t category, uint8_t other_category)
{
    uint8_t wanted[2] = { category, other_category };

    if (!status->blocks_known)
        return -1;

    for (int8_t on = 1; on >= 0; on--)
    {
        for (uint8_t pass = 0; pass < 2; pass++)
        {
            for (uint8_t index = 0; (index < OPENRIG_BLOCK_COUNT) && (wanted[pass] != 0); index++)
            {
                const OpenRigBlock* block = &status->block[status->chain_order[index]];

                if ((block->category == wanted[pass]) && (!on || (block->flags & BLOCK_FLAG_ON)))
                    return status->chain_order[index];
            }
        }
    }
    return -1;
}

static int find_knob(const OpenRigBlock* block, const char* name)
{
    const OpenRigCatalogModel* model = openrig_catalog_find_model(block->category, block->model);

    for (uint8_t index = 0; (model != NULL) && (index < OPENRIG_BLOCK_PARAMETER_COUNT); index++)
    {
        if ((model->parameter_used_mask & (1U << index)) && (strcmp(model->parameter[index], name) == 0))
            return index;
    }
    return -1;
}

static uint8_t cabs_on(const OpenRigStatus* status)
{
    for (uint8_t id = 0; id < OPENRIG_BLOCK_COUNT; id++)
    {
        if ((status->block[id].category == 33) && (status->block[id].flags & BLOCK_FLAG_ON))
            return 1;
    }
    return 0;
}

static void switch_cabs(const OpenRigStatus* status, uint8_t on)
{
    // both cabs off, or the first one back on
    for (uint8_t id = 0; id < OPENRIG_BLOCK_COUNT; id++)
    {
        if (status->block[id].category == 33)
        {
            openrig_usb_set_block_enabled(id, on);
            if (on)
                break;
        }
    }
}

static uint8_t apply(const CCEntry* entry, const OpenRigStatus* status, uint8_t value)
{
    int block;
    int knob;

    if (value > 127)
        return 0;

    switch (entry->kind)
    {
        case CC_PARAMETER:
            openrig_usb_set_parameter(entry->target, value);
            return 1;

        case CC_SWITCH:
            if (entry->target == OPENRIG_TUNER_PARAMETER_ID)
                openrig_usb_set_tuner(value >= CC_SWITCH_ON);
            else
                openrig_usb_set_parameter(entry->target, (value >= CC_SWITCH_ON) ? 127 : 0);
            return 1;

        case CC_BLOCK_POWER:
            block = find_block(status, entry->target, entry->other_category);
            if (block < 0)
                return 0;
            openrig_usb_set_block_enabled((uint8_t)block, value >= CC_SWITCH_ON);
            return 1;

        case CC_BLOCK_VALUE:
            block = find_block(status, entry->target, entry->other_category);
            if (block < 0)
                return 0;
            knob = find_knob(&status->block[block], entry->knob);
            if (knob < 0)
                return 0;
            openrig_usb_set_block_parameter((uint8_t)block, (uint8_t)knob, value);
            return 1;

        case CC_CAB_BYPASS:
            if (!status->blocks_known)
                return 0;
            switch_cabs(status, value < CC_SWITCH_ON);
            return 1;

        // a pedal that also sends its release (0) must not step twice
        case CC_PRESET_DOWN:
            if (value >= CC_SWITCH_ON)
                openrig_usb_step_preset(-1);
            return 1;

        case CC_PRESET_UP:
            if (value >= CC_SWITCH_ON)
                openrig_usb_step_preset(1);
            return 1;

        case CC_PRESET_SELECT:
            if (value >= OPENRIG_PRESET_COUNT)
                return 0;
            openrig_usb_select_preset(value);
            return 1;

        case CC_LOOPER:
            // a footswitch that also sends its release must not tap twice
            if (value >= CC_SWITCH_ON)
                openrig_usb_looper(entry->target, OPENRIG_LOOPER_SELECTED, 0);
            return 1;

        default:
            return 0;
    }
}

static uint8_t toggle(const CCEntry* entry, const OpenRigStatus* status, uint8_t value_1, uint8_t value_2)
{
    uint8_t now;
    int block;
    int knob;

    switch (entry->kind)
    {
        case CC_SWITCH:
            if (entry->target == FREEZE_PARAMETER_ID)
            {
                openrig_action_run(OPENRIG_ACTION_FREEZE);
                return 1;
            }
            if (entry->target == OPENRIG_TUNER_PARAMETER_ID)
                now = status->tuner_on ? 127 : 0;
            else
                now = status->parameters[entry->target];
            return apply(entry, status, (now >= CC_SWITCH_ON) ? 0 : 127);

        case CC_BLOCK_POWER:
            block = find_block(status, entry->target, entry->other_category);
            if (block < 0)
                return 0;
            return apply(entry, status, (status->block[block].flags & BLOCK_FLAG_ON) ? 0 : 127);

        case CC_CAB_BYPASS:
            return apply(entry, status, cabs_on(status) ? 127 : 0);

        case CC_PARAMETER:
            now = status->parameters[entry->target];
            return apply(entry, status, (now == value_1) ? value_2 : value_1);

        case CC_BLOCK_VALUE:
            block = find_block(status, entry->target, entry->other_category);
            if (block < 0)
                return 0;
            knob = find_knob(&status->block[block], entry->knob);
            if (knob < 0)
                return 0;
            now = status->block[block].parameter[knob];
            return apply(entry, status, (now == value_1) ? value_2 : value_1);

        case CC_LOOPER:
        case CC_PRESET_DOWN:
        case CC_PRESET_UP:
            return apply(entry, status, 127);

        default:
            return apply(entry, status, value_1);
    }
}

// The status is too large for the stacks of the MIDI and footswitch tasks
static OpenRigStatus* read_status(void)
{
    OpenRigStatus* status = malloc(sizeof(OpenRigStatus));

    if ((status != NULL) && !openrig_usb_get_status(status))
    {
        free(status);
        status = NULL;
    }
    return status;
}

uint8_t openrig_midi_cc(uint8_t cc, uint8_t value)
{
    const CCEntry* entry = find_entry(cc);
    OpenRigStatus* status = (entry != NULL) ? read_status() : NULL;
    uint8_t result = 0;

    if (status != NULL)
    {
        result = apply(entry, status, value);
        free(status);
    }
    return result;
}

uint8_t openrig_midi_cc_toggle(uint8_t cc, uint8_t value_1, uint8_t value_2)
{
    const CCEntry* entry = find_entry(cc);
    OpenRigStatus* status = (entry != NULL) ? read_status() : NULL;
    uint8_t result = 0;

    if (status != NULL)
    {
        result = toggle(entry, status, value_1, value_2);
        free(status);
    }
    return result;
}
