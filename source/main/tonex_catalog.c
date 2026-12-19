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

// The effects of the IK firmware under the names the OpenRig pages use: the blocks of tonex_link.c,
// with the parameters in its order. A ToneX knob turns 0 to 10 and the pages show 0 to 100.

#include "openrig_catalog.h"

#if CONFIG_TONEX_CONTROLLER_IK_STAGE

static const OpenRigCatalogModel k_models[] = {
    { 1, 0, "Noise Gate", { "Threshold", "Release", "Depth", "" }, 0x07 },
    { 2, 0, "Compressor", { "Threshold", "Make-up", "Attack", "" }, 0x07 },
    { 4, 0, "EQ", { "Bass Freq", "Mid Q", "Mid Freq", "Treble Freq" }, 0x0F },
    { 32, 0, "Amp", { "Gain", "Volume", "Presence", "Depth" }, 0x0F },
    { 33, 0, "Tone Model Cab", { "", "", "", "" }, 0x00 },
    { 33, 1, "VIR Cabinet", { "Resonance", "Mic 1 X", "Mic 1 Z", "Blend" }, 0x0F },
    { 33, 2, "No Cabinet", { "", "", "", "" }, 0x00 },
    { 6, 0, "Chorus", { "Rate", "Depth", "Level", "" }, 0x07 },
    { 6, 1, "Tremolo", { "Rate", "Shape", "Spread", "Level" }, 0x0F },
    { 6, 2, "Phaser", { "Rate", "Depth", "Level", "" }, 0x07 },
    { 6, 3, "Flanger", { "Rate", "Depth", "Feedback", "Level" }, 0x0F },
    { 6, 4, "Rotary", { "Speed", "Radius", "Spread", "Level" }, 0x0F },
    { 9, 0, "Digital Delay", { "Time", "Feedback", "Mix", "Ping-pong" }, 0x0F },
    { 9, 1, "Tape Delay", { "Time", "Feedback", "Mix", "Ping-pong" }, 0x0F },
    { 10, 0, "Spring 1", { "Time", "Pre-delay", "Color", "Mix" }, 0x0F },
    { 10, 1, "Spring 2", { "Time", "Pre-delay", "Color", "Mix" }, 0x0F },
    { 10, 2, "Spring 3", { "Time", "Pre-delay", "Color", "Mix" }, 0x0F },
    { 10, 3, "Spring 4", { "Time", "Pre-delay", "Color", "Mix" }, 0x0F },
    { 10, 4, "Room", { "Time", "Pre-delay", "Color", "Mix" }, 0x0F },
    { 10, 5, "Plate", { "Time", "Pre-delay", "Color", "Mix" }, 0x0F },
};

const OpenRigCatalogModel* openrig_catalog_find_model(uint8_t category, uint8_t model)
{
    for (size_t i = 0; i < (sizeof(k_models) / sizeof(k_models[0])); i++)
    {
        if ((k_models[i].category == category) && (k_models[i].model == model))
            return &k_models[i];
    }
    return NULL;
}

const char* openrig_catalog_category_name(uint8_t category)
{
    static const struct { uint8_t id; const char* name; } names[] = {
        { 1, "Gate" }, { 2, "Compressor" }, { 4, "EQ" }, { 6, "Modulation" }, { 9, "Delay" }, { 10, "Reverb" },
        { 32, "Amp" }, { 33, "Cab" },
    };
    for (size_t i = 0; i < (sizeof(names) / sizeof(names[0])); i++)
    {
        if (names[i].id == category)
            return names[i].name;
    }
    return "";
}

const char* openrig_catalog_block_slot(uint8_t id)
{
    static const char* slots[] = { "Gate", "Comp", "EQ", "Amp", "Cab", "Mod", "Delay", "Reverb" };

    return (id < (sizeof(slots) / sizeof(slots[0]))) ? slots[id] : "";
}


// ---- the editor of the app, in the format of CATALOG.md of the app: GET /stage/catalog
// Parameters not shown by the Stage have the ids TONEX_EDITOR_FIRST and on: the app takes ids 0 to 127.

#include <stdint.h>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "tonex_link.h"
#include "control.h"
#include "tonex_params.h"

// the parameter of the pedal for each id from TONEX_EDITOR_FIRST
static const uint8_t editor_source[] = {
    TONEX_PARAM_NOISE_GATE_THRESHOLD,   // 28
    TONEX_PARAM_NOISE_GATE_RELEASE,   // 29
    TONEX_PARAM_NOISE_GATE_DEPTH,   // 30
    TONEX_PARAM_NOISE_GATE_POST,   // 31
    TONEX_PARAM_COMP_THRESHOLD,   // 32
    TONEX_PARAM_COMP_MAKE_UP,   // 33
    TONEX_PARAM_COMP_ATTACK,   // 34
    TONEX_PARAM_COMP_POST,   // 35
    TONEX_PARAM_EQ_BASS_FREQ,   // 36
    TONEX_PARAM_EQ_MIDQ,   // 37
    TONEX_PARAM_EQ_MID_FREQ,   // 38
    TONEX_PARAM_EQ_TREBLE_FREQ,   // 39
    TONEX_PARAM_EQ_POST,   // 40
    TONEX_PARAM_MODULATION_MODEL,   // 41
    TONEX_PARAM_MODULATION_CHORUS_SYNC,   // 42
    TONEX_PARAM_MODULATION_CHORUS_TS,   // 43
    TONEX_PARAM_MODULATION_CHORUS_RATE,   // 44
    TONEX_PARAM_MODULATION_CHORUS_DEPTH,   // 45
    TONEX_PARAM_MODULATION_CHORUS_LEVEL,   // 46
    TONEX_PARAM_MODULATION_TREMOLO_SYNC,   // 47
    TONEX_PARAM_MODULATION_TREMOLO_TS,   // 48
    TONEX_PARAM_MODULATION_TREMOLO_RATE,   // 49
    TONEX_PARAM_MODULATION_TREMOLO_SHAPE,   // 50
    TONEX_PARAM_MODULATION_TREMOLO_SPREAD,   // 51
    TONEX_PARAM_MODULATION_TREMOLO_LEVEL,   // 52
    TONEX_PARAM_MODULATION_PHASER_SYNC,   // 53
    TONEX_PARAM_MODULATION_PHASER_TS,   // 54
    TONEX_PARAM_MODULATION_PHASER_RATE,   // 55
    TONEX_PARAM_MODULATION_PHASER_DEPTH,   // 56
    TONEX_PARAM_MODULATION_PHASER_LEVEL,   // 57
    TONEX_PARAM_MODULATION_FLANGER_SYNC,   // 58
    TONEX_PARAM_MODULATION_FLANGER_TS,   // 59
    TONEX_PARAM_MODULATION_FLANGER_RATE,   // 60
    TONEX_PARAM_MODULATION_FLANGER_DEPTH,   // 61
    TONEX_PARAM_MODULATION_FLANGER_FEEDBACK,   // 62
    TONEX_PARAM_MODULATION_FLANGER_LEVEL,   // 63
    TONEX_PARAM_MODULATION_ROTARY_SYNC,   // 64
    TONEX_PARAM_MODULATION_ROTARY_TS,   // 65
    TONEX_PARAM_MODULATION_ROTARY_SPEED,   // 66
    TONEX_PARAM_MODULATION_ROTARY_RADIUS,   // 67
    TONEX_PARAM_MODULATION_ROTARY_SPREAD,   // 68
    TONEX_PARAM_MODULATION_ROTARY_LEVEL,   // 69
    TONEX_PARAM_MODULATION_POST,   // 70
    TONEX_PARAM_DELAY_MODEL,   // 71
    TONEX_PARAM_DELAY_DIGITAL_SYNC,   // 72
    TONEX_PARAM_DELAY_DIGITAL_TS,   // 73
    TONEX_PARAM_DELAY_DIGITAL_TIME,   // 74
    TONEX_PARAM_DELAY_DIGITAL_FEEDBACK,   // 75
    TONEX_PARAM_DELAY_DIGITAL_MODE,   // 76
    TONEX_PARAM_DELAY_DIGITAL_MIX,   // 77
    TONEX_PARAM_DELAY_TAPE_SYNC,   // 78
    TONEX_PARAM_DELAY_TAPE_TS,   // 79
    TONEX_PARAM_DELAY_TAPE_TIME,   // 80
    TONEX_PARAM_DELAY_TAPE_FEEDBACK,   // 81
    TONEX_PARAM_DELAY_TAPE_MODE,   // 82
    TONEX_PARAM_DELAY_TAPE_MIX,   // 83
    TONEX_PARAM_DELAY_POST,   // 84
    TONEX_PARAM_REVERB_MODEL,   // 85
    TONEX_PARAM_REVERB_SPRING1_TIME,   // 86
    TONEX_PARAM_REVERB_SPRING1_PREDELAY,   // 87
    TONEX_PARAM_REVERB_SPRING1_COLOR,   // 88
    TONEX_PARAM_REVERB_SPRING1_MIX,   // 89
    TONEX_PARAM_REVERB_SPRING2_TIME,   // 90
    TONEX_PARAM_REVERB_SPRING2_PREDELAY,   // 91
    TONEX_PARAM_REVERB_SPRING2_COLOR,   // 92
    TONEX_PARAM_REVERB_SPRING2_MIX,   // 93
    TONEX_PARAM_REVERB_SPRING3_TIME,   // 94
    TONEX_PARAM_REVERB_SPRING3_PREDELAY,   // 95
    TONEX_PARAM_REVERB_SPRING3_COLOR,   // 96
    TONEX_PARAM_REVERB_SPRING3_MIX,   // 97
    TONEX_PARAM_REVERB_SPRING4_TIME,   // 98
    TONEX_PARAM_REVERB_SPRING4_PREDELAY,   // 99
    TONEX_PARAM_REVERB_SPRING4_COLOR,   // 100
    TONEX_PARAM_REVERB_SPRING4_MIX,   // 101
    TONEX_PARAM_REVERB_ROOM_TIME,   // 102
    TONEX_PARAM_REVERB_ROOM_PREDELAY,   // 103
    TONEX_PARAM_REVERB_ROOM_COLOR,   // 104
    TONEX_PARAM_REVERB_ROOM_MIX,   // 105
    TONEX_PARAM_REVERB_PLATE_TIME,   // 106
    TONEX_PARAM_REVERB_PLATE_PREDELAY,   // 107
    TONEX_PARAM_REVERB_PLATE_COLOR,   // 108
    TONEX_PARAM_REVERB_PLATE_MIX,   // 109
    TONEX_PARAM_REVERB_POSITION,   // 110
    TONEX_PARAM_MODEX_MIX,   // 111
    TONEX_PARAM_CABINET_TYPE,   // 112
    TONEX_PARAM_VIR_CABINET_MODEL,   // 113
    TONEX_PARAM_VIR_RESO,   // 114
    TONEX_PARAM_VIR_MIC_1,   // 115
    TONEX_PARAM_VIR_MIC_1_X,   // 116
    TONEX_PARAM_VIR_MIC_1_Z,   // 117
    TONEX_PARAM_VIR_MIC_2,   // 118
    TONEX_PARAM_VIR_MIC_2_X,   // 119
    TONEX_PARAM_VIR_MIC_2_Z,   // 120
    TONEX_PARAM_VIR_BLEND,   // 121
};
static const TonexEditorParam ed_0_0[] = {
    { 28, TONEX_PARAM_NOISE_GATE_THRESHOLD, "Threshold", "dB", 0, NULL },
    { 29, TONEX_PARAM_NOISE_GATE_RELEASE, "Release", "ms", 0, NULL },
    { 30, TONEX_PARAM_NOISE_GATE_DEPTH, "Depth", "dB", 0, NULL },
    { 31, TONEX_PARAM_NOISE_GATE_POST, "Position", "", 0, "Pre|Post" },
};
static const TonexEditorModel ed_0[] = {
    { 0, "Noise Gate", 4, ed_0_0 },
};
static const TonexEditorParam ed_1_0[] = {
    { 32, TONEX_PARAM_COMP_THRESHOLD, "Threshold", "dB", 0, NULL },
    { 33, TONEX_PARAM_COMP_MAKE_UP, "Make-up", "dB", 0, NULL },
    { 34, TONEX_PARAM_COMP_ATTACK, "Attack", "ms", 0, NULL },
    { 35, TONEX_PARAM_COMP_POST, "Position", "", 0, "Pre|Post" },
};
static const TonexEditorModel ed_1[] = {
    { 0, "Compressor", 4, ed_1_0 },
};
static const TonexEditorParam ed_2_0[] = {
    { TONEX_LINK_PARAM_BASS, TONEX_PARAM_EQ_BASS, "Bass", "", 1, NULL },
    { 36, TONEX_PARAM_EQ_BASS_FREQ, "Bass Freq", "Hz", 0, NULL },
    { TONEX_LINK_PARAM_MID, TONEX_PARAM_EQ_MID, "Mid", "", 1, NULL },
    { 37, TONEX_PARAM_EQ_MIDQ, "Mid Q", "", 1, NULL },
    { 38, TONEX_PARAM_EQ_MID_FREQ, "Mid Freq", "Hz", 0, NULL },
    { TONEX_LINK_PARAM_TREBLE, TONEX_PARAM_EQ_TREBLE, "Treble", "", 1, NULL },
    { 39, TONEX_PARAM_EQ_TREBLE_FREQ, "Treble Freq", "Hz", 0, NULL },
    { 40, TONEX_PARAM_EQ_POST, "Position", "", 0, "Pre|Post" },
};
static const TonexEditorModel ed_2[] = {
    { 0, "EQ", 8, ed_2_0 },
};
static const TonexEditorParam ed_3_0[] = {
    { 42, TONEX_PARAM_MODULATION_CHORUS_SYNC, "Sync", "", 0, "Off|On" },
    { 43, TONEX_PARAM_MODULATION_CHORUS_TS, "Time signature", "", 0, NULL },
    { 44, TONEX_PARAM_MODULATION_CHORUS_RATE, "Rate", "Hz", 1, NULL },
    { 45, TONEX_PARAM_MODULATION_CHORUS_DEPTH, "Depth", "%", 0, NULL },
    { 46, TONEX_PARAM_MODULATION_CHORUS_LEVEL, "Level", "", 1, NULL },
    { 70, TONEX_PARAM_MODULATION_POST, "Position", "", 0, "Pre|Post" },
};
static const TonexEditorParam ed_3_1[] = {
    { 47, TONEX_PARAM_MODULATION_TREMOLO_SYNC, "Sync", "", 0, "Off|On" },
    { 48, TONEX_PARAM_MODULATION_TREMOLO_TS, "Time signature", "", 0, NULL },
    { 49, TONEX_PARAM_MODULATION_TREMOLO_RATE, "Rate", "Hz", 1, NULL },
    { 50, TONEX_PARAM_MODULATION_TREMOLO_SHAPE, "Shape", "", 1, NULL },
    { 51, TONEX_PARAM_MODULATION_TREMOLO_SPREAD, "Spread", "%", 0, NULL },
    { 52, TONEX_PARAM_MODULATION_TREMOLO_LEVEL, "Level", "", 1, NULL },
    { 70, TONEX_PARAM_MODULATION_POST, "Position", "", 0, "Pre|Post" },
};
static const TonexEditorParam ed_3_2[] = {
    { 53, TONEX_PARAM_MODULATION_PHASER_SYNC, "Sync", "", 0, "Off|On" },
    { 54, TONEX_PARAM_MODULATION_PHASER_TS, "Time signature", "", 0, NULL },
    { 55, TONEX_PARAM_MODULATION_PHASER_RATE, "Rate", "Hz", 1, NULL },
    { 56, TONEX_PARAM_MODULATION_PHASER_DEPTH, "Depth", "%", 0, NULL },
    { 57, TONEX_PARAM_MODULATION_PHASER_LEVEL, "Level", "", 1, NULL },
    { 70, TONEX_PARAM_MODULATION_POST, "Position", "", 0, "Pre|Post" },
};
static const TonexEditorParam ed_3_3[] = {
    { 58, TONEX_PARAM_MODULATION_FLANGER_SYNC, "Sync", "", 0, "Off|On" },
    { 59, TONEX_PARAM_MODULATION_FLANGER_TS, "Time signature", "", 0, NULL },
    { 60, TONEX_PARAM_MODULATION_FLANGER_RATE, "Rate", "Hz", 1, NULL },
    { 61, TONEX_PARAM_MODULATION_FLANGER_DEPTH, "Depth", "%", 0, NULL },
    { 62, TONEX_PARAM_MODULATION_FLANGER_FEEDBACK, "Feedback", "%", 0, NULL },
    { 63, TONEX_PARAM_MODULATION_FLANGER_LEVEL, "Level", "", 1, NULL },
    { 70, TONEX_PARAM_MODULATION_POST, "Position", "", 0, "Pre|Post" },
};
static const TonexEditorParam ed_3_4[] = {
    { 64, TONEX_PARAM_MODULATION_ROTARY_SYNC, "Sync", "", 0, "Off|On" },
    { 65, TONEX_PARAM_MODULATION_ROTARY_TS, "Time signature", "", 0, NULL },
    { 66, TONEX_PARAM_MODULATION_ROTARY_SPEED, "Speed", "rpm", 0, NULL },
    { 67, TONEX_PARAM_MODULATION_ROTARY_RADIUS, "Radius", "mm", 0, NULL },
    { 68, TONEX_PARAM_MODULATION_ROTARY_SPREAD, "Spread", "%", 0, NULL },
    { 69, TONEX_PARAM_MODULATION_ROTARY_LEVEL, "Level", "", 1, NULL },
    { 70, TONEX_PARAM_MODULATION_POST, "Position", "", 0, "Pre|Post" },
};
static const TonexEditorModel ed_3[] = {
    { 0, "Chorus", 6, ed_3_0 },
    { 1, "Tremolo", 7, ed_3_1 },
    { 2, "Phaser", 6, ed_3_2 },
    { 3, "Flanger", 7, ed_3_3 },
    { 4, "Rotary", 7, ed_3_4 },
};
static const TonexEditorParam ed_4_0[] = {
    { 72, TONEX_PARAM_DELAY_DIGITAL_SYNC, "Sync", "", 0, "Off|On" },
    { 73, TONEX_PARAM_DELAY_DIGITAL_TS, "Time signature", "", 0, NULL },
    { 74, TONEX_PARAM_DELAY_DIGITAL_TIME, "Time", "ms", 0, NULL },
    { 75, TONEX_PARAM_DELAY_DIGITAL_FEEDBACK, "Feedback", "%", 0, NULL },
    { 76, TONEX_PARAM_DELAY_DIGITAL_MODE, "Ping-pong", "", 0, "Off|On" },
    { 77, TONEX_PARAM_DELAY_DIGITAL_MIX, "Mix", "%", 0, NULL },
    { 84, TONEX_PARAM_DELAY_POST, "Position", "", 0, "Pre|Post" },
};
static const TonexEditorParam ed_4_1[] = {
    { 78, TONEX_PARAM_DELAY_TAPE_SYNC, "Sync", "", 0, "Off|On" },
    { 79, TONEX_PARAM_DELAY_TAPE_TS, "Time signature", "", 0, NULL },
    { 80, TONEX_PARAM_DELAY_TAPE_TIME, "Time", "ms", 0, NULL },
    { 81, TONEX_PARAM_DELAY_TAPE_FEEDBACK, "Feedback", "%", 0, NULL },
    { 82, TONEX_PARAM_DELAY_TAPE_MODE, "Ping-pong", "", 0, "Off|On" },
    { 83, TONEX_PARAM_DELAY_TAPE_MIX, "Mix", "%", 0, NULL },
    { 84, TONEX_PARAM_DELAY_POST, "Position", "", 0, "Pre|Post" },
};
static const TonexEditorModel ed_4[] = {
    { 0, "Digital", 7, ed_4_0 },
    { 1, "Tape", 7, ed_4_1 },
};
static const TonexEditorParam ed_5_0[] = {
    { 86, TONEX_PARAM_REVERB_SPRING1_TIME, "Time", "", 1, NULL },
    { 87, TONEX_PARAM_REVERB_SPRING1_PREDELAY, "Pre-delay", "ms", 0, NULL },
    { 88, TONEX_PARAM_REVERB_SPRING1_COLOR, "Color", "", 1, NULL },
    { 89, TONEX_PARAM_REVERB_SPRING1_MIX, "Mix", "%", 0, NULL },
    { 110, TONEX_PARAM_REVERB_POSITION, "Position", "", 0, "Pre|Post" },
};
static const TonexEditorParam ed_5_1[] = {
    { 90, TONEX_PARAM_REVERB_SPRING2_TIME, "Time", "", 1, NULL },
    { 91, TONEX_PARAM_REVERB_SPRING2_PREDELAY, "Pre-delay", "ms", 0, NULL },
    { 92, TONEX_PARAM_REVERB_SPRING2_COLOR, "Color", "", 1, NULL },
    { 93, TONEX_PARAM_REVERB_SPRING2_MIX, "Mix", "%", 0, NULL },
    { 110, TONEX_PARAM_REVERB_POSITION, "Position", "", 0, "Pre|Post" },
};
static const TonexEditorParam ed_5_2[] = {
    { 94, TONEX_PARAM_REVERB_SPRING3_TIME, "Time", "", 1, NULL },
    { 95, TONEX_PARAM_REVERB_SPRING3_PREDELAY, "Pre-delay", "ms", 0, NULL },
    { 96, TONEX_PARAM_REVERB_SPRING3_COLOR, "Color", "", 1, NULL },
    { 97, TONEX_PARAM_REVERB_SPRING3_MIX, "Mix", "%", 0, NULL },
    { 110, TONEX_PARAM_REVERB_POSITION, "Position", "", 0, "Pre|Post" },
};
static const TonexEditorParam ed_5_3[] = {
    { 98, TONEX_PARAM_REVERB_SPRING4_TIME, "Time", "", 1, NULL },
    { 99, TONEX_PARAM_REVERB_SPRING4_PREDELAY, "Pre-delay", "ms", 0, NULL },
    { 100, TONEX_PARAM_REVERB_SPRING4_COLOR, "Color", "", 1, NULL },
    { 101, TONEX_PARAM_REVERB_SPRING4_MIX, "Mix", "%", 0, NULL },
    { 110, TONEX_PARAM_REVERB_POSITION, "Position", "", 0, "Pre|Post" },
};
static const TonexEditorParam ed_5_4[] = {
    { 102, TONEX_PARAM_REVERB_ROOM_TIME, "Time", "", 1, NULL },
    { 103, TONEX_PARAM_REVERB_ROOM_PREDELAY, "Pre-delay", "ms", 0, NULL },
    { 104, TONEX_PARAM_REVERB_ROOM_COLOR, "Color", "", 1, NULL },
    { 105, TONEX_PARAM_REVERB_ROOM_MIX, "Mix", "%", 0, NULL },
    { 110, TONEX_PARAM_REVERB_POSITION, "Position", "", 0, "Pre|Post" },
};
static const TonexEditorParam ed_5_5[] = {
    { 106, TONEX_PARAM_REVERB_PLATE_TIME, "Time", "", 1, NULL },
    { 107, TONEX_PARAM_REVERB_PLATE_PREDELAY, "Pre-delay", "ms", 0, NULL },
    { 108, TONEX_PARAM_REVERB_PLATE_COLOR, "Color", "", 1, NULL },
    { 109, TONEX_PARAM_REVERB_PLATE_MIX, "Mix", "%", 0, NULL },
    { 110, TONEX_PARAM_REVERB_POSITION, "Position", "", 0, "Pre|Post" },
};
static const TonexEditorModel ed_5[] = {
    { 0, "Spring 1", 5, ed_5_0 },
    { 1, "Spring 2", 5, ed_5_1 },
    { 2, "Spring 3", 5, ed_5_2 },
    { 3, "Spring 4", 5, ed_5_3 },
    { 4, "Room", 5, ed_5_4 },
    { 5, "Plate", 5, ed_5_5 },
};
static const TonexEditorParam ed_6_0[] = {
    { TONEX_LINK_PARAM_GAIN, TONEX_PARAM_MODEL_GAIN, "Gain", "", 1, NULL },
    { TONEX_LINK_PARAM_VOLUME, TONEX_PARAM_MODEL_VOLUME, "Volume", "", 1, NULL },
    { TONEX_LINK_PARAM_PRESENCE, TONEX_PARAM_MODEL_PRESENCE, "Presence", "", 1, NULL },
    { TONEX_LINK_PARAM_DEPTH, TONEX_PARAM_MODEL_DEPTH, "Depth", "", 1, NULL },
    { 111, TONEX_PARAM_MODEX_MIX, "Mix", "%", 0, NULL },
};
static const TonexEditorModel ed_6[] = {
    { 0, "Amp", 5, ed_6_0 },
};
static const TonexEditorParam ed_7_1[] = {
    { 113, TONEX_PARAM_VIR_CABINET_MODEL, "Cabinet", "", 0, NULL },
    { 114, TONEX_PARAM_VIR_RESO, "Resonance", "", 1, NULL },
    { 115, TONEX_PARAM_VIR_MIC_1, "Mic 1", "", 0, NULL },
    { 116, TONEX_PARAM_VIR_MIC_1_X, "Mic 1 X", "", 1, NULL },
    { 117, TONEX_PARAM_VIR_MIC_1_Z, "Mic 1 Z", "", 1, NULL },
    { 118, TONEX_PARAM_VIR_MIC_2, "Mic 2", "", 0, NULL },
    { 119, TONEX_PARAM_VIR_MIC_2_X, "Mic 2 X", "", 1, NULL },
    { 120, TONEX_PARAM_VIR_MIC_2_Z, "Mic 2 Z", "", 1, NULL },
    { 121, TONEX_PARAM_VIR_BLEND, "Blend", "%", 0, NULL },
};
static const TonexEditorModel ed_7[] = {
    { 0, "Tone Model", 0, NULL },
    { 1, "VIR", 9, ed_7_1 },
    { 2, "No Cab", 0, NULL },
};
static const TonexEditorCategory ed_categories[] = {
    { 1, 0, 1, ed_0 },   // Gate
    { 2, 0, 1, ed_1 },   // Comp
    { 4, 0, 1, ed_2 },   // EQ
    { 6, 41, 5, ed_3 },   // Mod
    { 9, 71, 2, ed_4 },   // Delay
    { 10, 85, 6, ed_5 },   // Reverb
    { 32, 0, 1, ed_6 },   // Amp
    { 33, 112, 3, ed_7 },   // Cab
};

const TonexEditorCategory* tonex_editor_categories(uint8_t* count)
{
    *count = (uint8_t)(sizeof(ed_categories) / sizeof(ed_categories[0]));
    return ed_categories;
}

uint8_t tonex_editor_count(void)
{
    return (uint8_t)sizeof(editor_source);
}

int tonex_editor_source(uint8_t id)
{
    return ((id >= TONEX_EDITOR_FIRST) && (id < TONEX_EDITOR_FIRST + sizeof(editor_source))) ?
           editor_source[id - TONEX_EDITOR_FIRST] : -1;
}

#endif
