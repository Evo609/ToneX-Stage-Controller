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

#endif
