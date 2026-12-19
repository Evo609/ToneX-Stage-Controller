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

// The IK code keeps the pedal's state in tonex_params and control; this reads it, and sends changes
// through usb_modify_parameter and usb_set_preset like the original controller does.

#include "sdkconfig.h"

#if CONFIG_TONEX_CONTROLLER_IK_STAGE

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "esp_err.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"

#include "tonex_link.h"
#include "openrig_catalog.h"

#include "control.h"
#include "tonex_params.h"
#include "usb_comms.h"

#define PRESET_COUNT    20      // of a ToneX One
#define NONE            0xFFFF

typedef struct
{
    uint16_t parameter[OPENRIG_BLOCK_PARAMETER_COUNT];
} ModelParams;

// What each block switches and edits. "model" is a parameter that picks one of "models".
typedef struct
{
    uint8_t category;           // as OpenRig numbers them, for the pictures and the names
    uint16_t enable;
    uint16_t post;              // after the amp
    uint16_t model;
    uint8_t models;
    ModelParams param[6];
} BlockDef;

static const BlockDef block_def[TONEX_LINK_BLOCK_COUNT] =
{
    [TONEX_LINK_GATE] = { 1, TONEX_PARAM_NOISE_GATE_ENABLE, TONEX_PARAM_NOISE_GATE_POST, NONE, 1,
        { { { TONEX_PARAM_NOISE_GATE_THRESHOLD, TONEX_PARAM_NOISE_GATE_RELEASE, TONEX_PARAM_NOISE_GATE_DEPTH, NONE } } } },
    [TONEX_LINK_COMP] = { 2, TONEX_PARAM_COMP_ENABLE, TONEX_PARAM_COMP_POST, NONE, 1,
        { { { TONEX_PARAM_COMP_THRESHOLD, TONEX_PARAM_COMP_MAKE_UP, TONEX_PARAM_COMP_ATTACK, NONE } } } },
    // always on; its levels are the Bass, Mid and Treble knobs
    [TONEX_LINK_EQ] = { 4, NONE, TONEX_PARAM_EQ_POST, NONE, 1,
        { { { TONEX_PARAM_EQ_BASS_FREQ, TONEX_PARAM_EQ_MIDQ, TONEX_PARAM_EQ_MID_FREQ, TONEX_PARAM_EQ_TREBLE_FREQ } } } },
    [TONEX_LINK_AMP] = { 32, TONEX_PARAM_MODEL_AMP_ENABLE, NONE, NONE, 1,
        { { { TONEX_PARAM_MODEL_GAIN, TONEX_PARAM_MODEL_VOLUME, TONEX_PARAM_MODEL_PRESENCE, TONEX_PARAM_MODEL_DEPTH } } } },
    // on and off is the choice between the cabinet of the tone model and none
    [TONEX_LINK_CAB] = { 33, NONE, NONE, TONEX_PARAM_CABINET_TYPE, 3,
        { { { NONE, NONE, NONE, NONE } },
          { { TONEX_PARAM_VIR_RESO, TONEX_PARAM_VIR_MIC_1_X, TONEX_PARAM_VIR_MIC_1_Z, TONEX_PARAM_VIR_BLEND } },
          { { NONE, NONE, NONE, NONE } } } },
    [TONEX_LINK_MOD] = { 6, TONEX_PARAM_MODULATION_ENABLE, TONEX_PARAM_MODULATION_POST, TONEX_PARAM_MODULATION_MODEL, 5,
        { { { TONEX_PARAM_MODULATION_CHORUS_RATE, TONEX_PARAM_MODULATION_CHORUS_DEPTH, TONEX_PARAM_MODULATION_CHORUS_LEVEL, NONE } },
          { { TONEX_PARAM_MODULATION_TREMOLO_RATE, TONEX_PARAM_MODULATION_TREMOLO_SHAPE, TONEX_PARAM_MODULATION_TREMOLO_SPREAD,
              TONEX_PARAM_MODULATION_TREMOLO_LEVEL } },
          { { TONEX_PARAM_MODULATION_PHASER_RATE, TONEX_PARAM_MODULATION_PHASER_DEPTH, TONEX_PARAM_MODULATION_PHASER_LEVEL, NONE } },
          { { TONEX_PARAM_MODULATION_FLANGER_RATE, TONEX_PARAM_MODULATION_FLANGER_DEPTH, TONEX_PARAM_MODULATION_FLANGER_FEEDBACK,
              TONEX_PARAM_MODULATION_FLANGER_LEVEL } },
          { { TONEX_PARAM_MODULATION_ROTARY_SPEED, TONEX_PARAM_MODULATION_ROTARY_RADIUS, TONEX_PARAM_MODULATION_ROTARY_SPREAD,
              TONEX_PARAM_MODULATION_ROTARY_LEVEL } } } },
    [TONEX_LINK_DELAY] = { 9, TONEX_PARAM_DELAY_ENABLE, TONEX_PARAM_DELAY_POST, TONEX_PARAM_DELAY_MODEL, 2,
        { { { TONEX_PARAM_DELAY_DIGITAL_TIME, TONEX_PARAM_DELAY_DIGITAL_FEEDBACK, TONEX_PARAM_DELAY_DIGITAL_MIX,
              TONEX_PARAM_DELAY_DIGITAL_MODE } },
          { { TONEX_PARAM_DELAY_TAPE_TIME, TONEX_PARAM_DELAY_TAPE_FEEDBACK, TONEX_PARAM_DELAY_TAPE_MIX, TONEX_PARAM_DELAY_TAPE_MODE } } } },
    [TONEX_LINK_REVERB] = { 10, TONEX_PARAM_REVERB_ENABLE, TONEX_PARAM_REVERB_POSITION, TONEX_PARAM_REVERB_MODEL, 6,
        { { { TONEX_PARAM_REVERB_SPRING1_TIME, TONEX_PARAM_REVERB_SPRING1_PREDELAY, TONEX_PARAM_REVERB_SPRING1_COLOR,
              TONEX_PARAM_REVERB_SPRING1_MIX } },
          { { TONEX_PARAM_REVERB_SPRING2_TIME, TONEX_PARAM_REVERB_SPRING2_PREDELAY, TONEX_PARAM_REVERB_SPRING2_COLOR,
              TONEX_PARAM_REVERB_SPRING2_MIX } },
          { { TONEX_PARAM_REVERB_SPRING3_TIME, TONEX_PARAM_REVERB_SPRING3_PREDELAY, TONEX_PARAM_REVERB_SPRING3_COLOR,
              TONEX_PARAM_REVERB_SPRING3_MIX } },
          { { TONEX_PARAM_REVERB_SPRING4_TIME, TONEX_PARAM_REVERB_SPRING4_PREDELAY, TONEX_PARAM_REVERB_SPRING4_COLOR,
              TONEX_PARAM_REVERB_SPRING4_MIX } },
          { { TONEX_PARAM_REVERB_ROOM_TIME, TONEX_PARAM_REVERB_ROOM_PREDELAY, TONEX_PARAM_REVERB_ROOM_COLOR,
              TONEX_PARAM_REVERB_ROOM_MIX } },
          { { TONEX_PARAM_REVERB_PLATE_TIME, TONEX_PARAM_REVERB_PLATE_PREDELAY, TONEX_PARAM_REVERB_PLATE_COLOR,
              TONEX_PARAM_REVERB_PLATE_MIX } } } },
};

// The order on the screen: the blocks before the amp, the amp and its cabinet, the blocks after it
static const uint8_t movable[] =
{
    TONEX_LINK_GATE, TONEX_LINK_COMP, TONEX_LINK_EQ, TONEX_LINK_MOD, TONEX_LINK_DELAY, TONEX_LINK_REVERB
};

typedef struct
{
    uint8_t id;
    uint16_t parameter;
    uint8_t inverted;           // 127 is the pedal's 0
} SettingDef;

static const SettingDef setting_def[] =
{
    { TONEX_LINK_PARAM_GAIN, TONEX_PARAM_MODEL_GAIN, 0 },
    { TONEX_LINK_PARAM_BASS, TONEX_PARAM_EQ_BASS, 0 },
    { TONEX_LINK_PARAM_MID, TONEX_PARAM_EQ_MID, 0 },
    { TONEX_LINK_PARAM_TREBLE, TONEX_PARAM_EQ_TREBLE, 0 },
    { TONEX_LINK_PARAM_VOLUME, TONEX_PARAM_MODEL_VOLUME, 0 },
    { TONEX_LINK_PARAM_PRESENCE, TONEX_PARAM_MODEL_PRESENCE, 0 },
    { TONEX_LINK_PARAM_DEPTH, TONEX_PARAM_MODEL_DEPTH, 0 },
    { TONEX_LINK_PARAM_BYPASS, TONEX_GLOBAL_BYPASS, 0 },
    { TONEX_LINK_PARAM_MASTER, TONEX_GLOBAL_MASTER_VOLUME, 0 },
    { TONEX_LINK_PARAM_CAB_SIM, TONEX_GLOBAL_CABSIM_BYPASS, 1 },
    { TONEX_LINK_PARAM_TEMPO_GLOBAL, TONEX_GLOBAL_TEMPO_SOURCE, 0 },
    { TONEX_LINK_PARAM_INPUT_TRIM, TONEX_GLOBAL_INPUT_TRIM, 0 },
    { TONEX_LINK_PARAM_DIRECT_MONITOR, TONEX_GLOBAL_DIRECT_MONITOR, 0 },
    { TONEX_LINK_PARAM_BPM, TONEX_GLOBAL_BPM, 0 },
};

uint8_t tonex_link_to_127(float value, float min, float max)
{
    float scaled;

    if (max <= min)
        return 0;
    scaled = ((value - min) * 127.0f) / (max - min);
    return (scaled <= 0.0f) ? 0 : ((scaled >= 127.0f) ? 127 : (uint8_t)lroundf(scaled));
}

float tonex_link_from_127(uint8_t value, float min, float max)
{
    return min + (((max - min) * (float)((value > 127) ? 127 : value)) / 127.0f);
}

// The input trim is shown as OpenRig shows it, with 0 dB in the middle
static uint8_t trim_to_127(float db)
{
    int value = (db <= 0.0f) ? (int)lroundf(64.0f + ((db * 64.0f) / 15.0f)) : (int)lroundf(64.0f + ((db * 63.0f) / 15.0f));

    return (uint8_t)((value < 0) ? 0 : ((value > 127) ? 127 : value));
}

static float trim_from_127(uint8_t value)
{
    return (value <= 64) ? ((((float)value - 64.0f) * 15.0f) / 64.0f) : ((((float)value - 64.0f) * 15.0f) / 63.0f);
}

// Switches are 0 or 1 in the pedal
static uint8_t is_switch(const tModellerParameter* param)
{
    return param->Type == MODELLER_PARAM_TYPE_SWITCH;
}

static uint8_t read_127(const tModellerParameter* params, uint16_t index, uint8_t inverted)
{
    const tModellerParameter* param = &params[index];
    uint8_t value;

    if (index == TONEX_GLOBAL_INPUT_TRIM)
        return trim_to_127(param->Value);
    value = is_switch(param) ? ((param->Value >= 0.5f) ? 127 : 0) : tonex_link_to_127(param->Value, param->Min, param->Max);
    return inverted ? (uint8_t)(127 - value) : value;
}

static float write_value(const tModellerParameter* params, uint16_t index, uint8_t value, uint8_t inverted)
{
    const tModellerParameter* param = &params[index];

    if (inverted)
        value = (uint8_t)(127 - ((value > 127) ? 127 : value));
    if (index == TONEX_GLOBAL_INPUT_TRIM)
        return trim_from_127(value);
    if (is_switch(param))
        return (value >= 64) ? 1.0f : 0.0f;
    // lists such as the time signature take whole numbers
    if (param->Type == MODELLER_PARAM_TYPE_SELECT)
        return roundf(tonex_link_from_127(value, param->Min, param->Max));
    return tonex_link_from_127(value, param->Min, param->Max);
}

static uint8_t model_of(const tModellerParameter* params, uint8_t block)
{
    const BlockDef* def = &block_def[block];
    int model;

    if (def->model == NONE)
        return 0;
    model = (int)lroundf(params[def->model].Value);
    return (uint8_t)((model < 0) ? 0 : ((model >= def->models) ? (def->models - 1) : model));
}

static uint8_t enabled_of(const tModellerParameter* params, uint8_t block)
{
    const BlockDef* def = &block_def[block];

    if (block == TONEX_LINK_CAB)
        return model_of(params, block) != TONEX_CABINET_DISABLED;
    return (def->enable == NONE) || (params[def->enable].Value >= 0.5f);
}

static void change(uint16_t index, float value)
{
    tModellerParameter* params;

    // the IK code only sends what differs, and the queue merges a drag
    if (tonex_params_get_locked_access(&params) == ESP_OK)
    {
        uint8_t same = fabsf(params[index].Value - value) < 1e-4f;

        tonex_params_release_locked_access();
        if (same)
            return;
    }
    usb_modify_parameter(index, value);
}

uint8_t tonex_link_active(void)
{
    uint8_t type = usb_get_connected_modeller_type();

    return (type == AMP_MODELLER_TONEX_ONE) || (type == AMP_MODELLER_TONEX_ONE_PLUS);
}

// The pedal needs a moment to confirm a preset. The screen shows the one asked for at once, and a
// second tap goes on from it, so that quick taps are not lost.
#define TARGET_TIMEOUT_US   2000000
static uint8_t target_slot = 255;
static int64_t target_time;

static uint8_t current_slot(void)
{
    uint8_t slot = (uint8_t)control_get_current_preset_index();

    if (target_slot < PRESET_COUNT)
    {
        if ((slot == target_slot) || ((esp_timer_get_time() - target_time) > TARGET_TIMEOUT_US))
            target_slot = 255;
        else
            slot = target_slot;
    }
    return slot;
}

void tonex_link_note_preset(uint32_t slot)
{
    if (slot < PRESET_COUNT)
    {
        target_slot = (uint8_t)slot;
        target_time = esp_timer_get_time();
    }
}

void tonex_link_get_status(OpenRigStatus* status)
{
    tModellerParameter* params;
    uint8_t ready = control_get_sync_complete();
    uint8_t slot = current_slot();
    uint8_t place = 0;

    memset(status, 0, sizeof(*status));
    status->connected = tonex_link_active();
    if (!status->connected)
        return;
    status->hello_status = ready ? OPENRIG_HELLO_OK : OPENRIG_HELLO_WAITING;
    status->active_slot = (slot < PRESET_COUNT) ? slot : 0;
    status->presets_known = ready;
    status->blocks_known = ready;
    status->parameters_known = ready;

    for (uint8_t index = 0; index < PRESET_COUNT; index++)
    {
        status->preset[index].flags = 1;
        control_get_preset_name(index, status->preset[index].name, OPENRIG_PRESET_NAME_LENGTH);
    }
    memcpy(status->preset_name, status->preset[status->active_slot].name, sizeof(status->preset_name));

    if (tonex_params_get_locked_access(&params) != ESP_OK)
    {
        status->blocks_known = 0;
        status->parameters_known = 0;
        return;
    }

    for (uint8_t index = 0; index < (sizeof(setting_def) / sizeof(setting_def[0])); index++)
    {
        status->parameters[setting_def[index].id] = read_127(params, setting_def[index].parameter, setting_def[index].inverted);
        status->parameter_valid[setting_def[index].id] = 1;
    }

    for (uint8_t block = 0; block < TONEX_LINK_BLOCK_COUNT; block++)
    {
        const BlockDef* def = &block_def[block];
        uint8_t model = model_of(params, block);
        OpenRigBlock* out = &status->block[block];

        out->id = block;
        out->category = def->category;
        out->model = model;
        out->flags = enabled_of(params, block) ? 1 : 0;
        for (uint8_t index = 0; index < OPENRIG_BLOCK_PARAMETER_COUNT; index++)
        {
            uint16_t parameter = def->param[model].parameter[index];

            out->parameter[index] = (parameter == NONE) ? 0 : read_127(params, parameter, 0);
        }
    }

    // before the amp, the amp and its cabinet, after the amp
    for (uint8_t pass = 0; pass < 2; pass++)
    {
        for (uint8_t index = 0; index < sizeof(movable); index++)
        {
            uint16_t post = block_def[movable[index]].post;

            if ((params[post].Value >= 0.5f) == (pass == 1))
                status->chain_order[place++] = movable[index];
        }
        if (pass == 0)
        {
            status->chain_order[place++] = TONEX_LINK_AMP;
            status->chain_order[place++] = TONEX_LINK_CAB;
        }
    }
    tonex_params_release_locked_access();

    // the rest are empty
    for (uint8_t block = TONEX_LINK_BLOCK_COUNT; block < OPENRIG_BLOCK_COUNT; block++)
    {
        status->block[block].id = block;
        status->chain_order[place++] = block;
    }
}

void tonex_link_step_preset(int delta, uint8_t wrap)
{
    int next = (int)current_slot() + delta;

    if (wrap)
        next = ((next % PRESET_COUNT) + PRESET_COUNT) % PRESET_COUNT;
    else if ((next < 0) || (next >= PRESET_COUNT))
        return;
    target_slot = (uint8_t)next;
    target_time = esp_timer_get_time();
    usb_set_preset((uint32_t)next);
}

void tonex_link_select_preset(uint8_t slot)
{
    if (slot < PRESET_COUNT)
    {
        target_slot = slot;
        target_time = esp_timer_get_time();
        usb_set_preset(slot);
    }
}

uint16_t tonex_link_raw_count(void)
{
    return TONEX_PARAM_LAST;
}

static uint8_t raw_type(const tModellerParameter* param)
{
    return (param->Type == MODELLER_PARAM_TYPE_SWITCH) ? TONEX_LINK_RAW_TYPE_SWITCH :
           (param->Type == MODELLER_PARAM_TYPE_SELECT) ? TONEX_LINK_RAW_TYPE_SELECT : TONEX_LINK_RAW_TYPE_RANGE;
}

uint16_t tonex_link_read_raw(TonexLinkRaw* raw, uint16_t count)
{
    tModellerParameter* params;

    if (count > TONEX_PARAM_LAST)
        count = TONEX_PARAM_LAST;
    // the ranges and types are known without a pedal; the values only mean something with one
    if (tonex_params_get_locked_access(&params) != ESP_OK)
        return 0;
    for (uint16_t index = 0; index < count; index++)
    {
        const tModellerParameter* param = &params[index];
        long whole = lroundf(param->Value);

        raw[index].type = raw_type(param);
        raw[index].min = param->Min;
        raw[index].max = param->Max;
        if (raw[index].type == TONEX_LINK_RAW_TYPE_SWITCH)
            raw[index].value = param->Value >= 0.5f;
        else if (raw[index].type == TONEX_LINK_RAW_TYPE_SELECT)
            raw[index].value = (uint8_t)((whole < 0) ? 0 : ((whole > 255) ? 255 : whole));
        else
            raw[index].value = tonex_link_to_127(param->Value, param->Min, param->Max);
    }
    tonex_params_release_locked_access();
    return count;
}

// A parameter of the editor: written as the pedal takes it
static void set_raw(uint16_t index, uint8_t value)
{
    tModellerParameter* params;
    float pedal;

    if ((index >= TONEX_PARAM_LAST) || (tonex_params_get_locked_access(&params) != ESP_OK))
        return;
    switch (raw_type(&params[index]))
    {
        case TONEX_LINK_RAW_TYPE_SWITCH:
            pedal = value ? 1.0f : 0.0f;
            break;
        case TONEX_LINK_RAW_TYPE_SELECT:
            pedal = (float)value;
            if (pedal < params[index].Min) pedal = params[index].Min;
            if (pedal > params[index].Max) pedal = params[index].Max;
            break;
        default:
            pedal = tonex_link_from_127((value > 127) ? 127 : value, params[index].Min, params[index].Max);
            break;
    }
    tonex_params_release_locked_access();
    change(index, pedal);
}

void tonex_link_set_parameter(uint8_t parameter, uint8_t value)
{
    tModellerParameter* params;

    if (parameter >= TONEX_EDITOR_FIRST)
    {
        int source = tonex_editor_source(parameter);

        if (source >= 0)
            set_raw((uint16_t)source, value);
        return;
    }

    for (uint8_t index = 0; index < (sizeof(setting_def) / sizeof(setting_def[0])); index++)
    {
        const SettingDef* def = &setting_def[index];
        float pedal;

        if (def->id != parameter)
            continue;
        if (tonex_params_get_locked_access(&params) != ESP_OK)
            return;
        pedal = write_value(params, def->parameter, value, def->inverted);
        tonex_params_release_locked_access();
        change(def->parameter, pedal);
        return;
    }
}

void tonex_link_set_block_enabled(uint8_t block, uint8_t enabled)
{
    const BlockDef* def;

    if (block >= TONEX_LINK_BLOCK_COUNT)
        return;
    def = &block_def[block];
    if (block == TONEX_LINK_CAB)
        change(TONEX_PARAM_CABINET_TYPE, enabled ? (float)TONEX_CABINET_TONE_MODEL : (float)TONEX_CABINET_DISABLED);
    else if (def->enable != NONE)
        change(def->enable, enabled ? 1.0f : 0.0f);
}

void tonex_link_toggle_block_enabled(uint8_t block)
{
    tModellerParameter* params;
    uint8_t on;

    if ((block >= TONEX_LINK_BLOCK_COUNT) || (tonex_params_get_locked_access(&params) != ESP_OK))
        return;
    on = enabled_of(params, block);
    tonex_params_release_locked_access();
    tonex_link_set_block_enabled(block, !on);
}

void tonex_link_set_block_model(uint8_t block, uint8_t model)
{
    if ((block >= TONEX_LINK_BLOCK_COUNT) || (block_def[block].model == NONE) || (model >= block_def[block].models))
        return;
    change(block_def[block].model, (float)model);
}

void tonex_link_set_block_parameter(uint8_t block, uint8_t index, uint8_t value)
{
    tModellerParameter* params;
    uint16_t parameter;
    float pedal;

    if ((block >= TONEX_LINK_BLOCK_COUNT) || (index >= OPENRIG_BLOCK_PARAMETER_COUNT) ||
        (tonex_params_get_locked_access(&params) != ESP_OK))
        return;
    parameter = block_def[block].param[model_of(params, block)].parameter[index];
    pedal = (parameter == NONE) ? 0.0f : write_value(params, parameter, value, 0);
    tonex_params_release_locked_access();
    if (parameter != NONE)
        change(parameter, pedal);
}

#endif // CONFIG_TONEX_CONTROLLER_IK_STAGE
